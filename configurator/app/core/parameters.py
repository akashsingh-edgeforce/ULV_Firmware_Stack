"""
Parameter schema — the single source of truth shared with the firmware.

Every key here MUST match a key the firmware's config_store registers
(see ../../docs/SERIAL_PROTOCOL.md and firmware/src/core/config_store/). The UI
auto-generates a field per Param; the protocol layer reads/writes by `key`.

Defaults below mirror the firmware defaults (verified against a live `DUMP`), so
an unconfigured board and a freshly-opened UI agree.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Optional


# ── Section identifiers (also the Notebook tab order) ──
SEC_VEHICLE = "Vehicle"
SEC_TX = "Transmitter"
SEC_OUTPUT = "Output"
SEC_SKID = "Skid Tuning"
SEC_ACK = "Ackermann Tuning"

SECTION_ORDER = [SEC_VEHICLE, SEC_TX, SEC_OUTPUT, SEC_SKID, SEC_ACK]


@dataclass
class Param:
    key: str                         # NVS key — contract with firmware
    label: str                       # UI label
    kind: str                        # 'enum' | 'int' | 'float' | 'bool'
    section: str
    default: float | int
    options: Optional[list[tuple[int, str]]] = None   # for 'enum'
    lo: Optional[float] = None
    hi: Optional[float] = None
    step: Optional[float] = None
    unit: str = ""
    group: str = ""                  # sub-group within a section (e.g. "Throttle")
    help: str = ""
    # Show this field only when another param (selector) has a given value.
    depends_key: Optional[str] = None
    depends_val: Optional[int] = None

    # ── value coercion for the wire protocol ──
    def to_wire(self, value) -> str:
        if self.kind == "float":
            return f"{float(value):.4f}"
        return str(int(round(float(value))))

    def from_wire(self, text: str):
        text = text.strip()
        if self.kind == "float":
            return float(text)
        return int(float(text))

    def coerce(self, value):
        """Validate/clamp a UI value to this param's type and range."""
        if self.kind == "float":
            v = float(value)
        else:
            v = int(round(float(value)))
        if self.kind == "bool":
            v = 1 if v else 0
        if self.lo is not None and v < self.lo:
            v = self.lo if self.kind == "float" else int(self.lo)
        if self.hi is not None and v > self.hi:
            v = self.hi if self.kind == "float" else int(self.hi)
        return v


# ── Enum option tables ──
STEER_OPTS = [(0, "Skid-steer"), (1, "Ackermann")]
TX_OPTS = [(0, "ELRS / CRSF"), (1, "S.Bus (Futaba/FrSky)"), (2, "i-BUS (FlySky)")]
OUTPUT_OPTS = [(0, "External DAC (MCP4922 SPI)"),
               (1, "Onboard DAC (GPIO25/26)"),
               (2, "CAN (not implemented)")]
MIX_OPTS = [(0, "Mode 0 (classic)"), (1, "Mode 1 (blended)")]


def _axis(prefix: str, label: str, def_ch: int) -> list[Param]:
    """Five params for an analog axis: channel + center/min/max + reverse."""
    g = label
    return [
        Param(f"{prefix}_ch", "Channel", "int", SEC_TX, def_ch, lo=0, hi=16,
              group=g, help="RC channel 1–16 (0 = disabled)"),
        Param(f"{prefix}_ctr", "Center", "int", SEC_TX, 992, lo=0, hi=2047, group=g),
        Param(f"{prefix}_min", "Min", "int", SEC_TX, 174, lo=0, hi=2047, group=g),
        Param(f"{prefix}_max", "Max", "int", SEC_TX, 1811, lo=0, hi=2047, group=g),
        Param(f"{prefix}_rev", "Reverse", "bool", SEC_TX, 0, group=g),
    ]


def _switch(prefix: str, label: str, def_ch: int) -> list[Param]:
    """Three params for a switch: channel + threshold + on-high."""
    g = label
    return [
        Param(f"{prefix}_ch", "Channel", "int", SEC_TX, def_ch, lo=0, hi=16,
              group=g, help="RC channel 1–16 (0 = disabled)"),
        Param(f"{prefix}_th", "Threshold", "int", SEC_TX, 1500, lo=0, hi=2047, group=g),
        Param(f"{prefix}_hi", "On when above", "bool", SEC_TX, 1, group=g,
              help="ON when channel value is above the threshold"),
    ]


# ── The full ordered parameter list ──
PARAMETERS: list[Param] = [
    # Vehicle / selectors
    Param("steer_type", "Steering type", "enum", SEC_VEHICLE, 0, options=STEER_OPTS,
          help="Reboot required to switch the active steering path"),

    # Transmitter
    Param("tx_type", "Transmitter", "enum", SEC_TX, 0, options=TX_OPTS,
          group="Receiver", help="Reboot required to switch receiver"),
    *_axis("thr", "Throttle", 3),
    *_axis("str", "Steering / Yaw", 1),
    *_switch("arm", "Arm", 8),
    *_switch("mode", "Mode (Manual/Auto)", 5),
    *_switch("dm", "Dead-man", 9),
    *_switch("led", "LED", 7),
    *_switch("pld", "Payload", 6),

    # Output
    Param("output_mode", "Output driver", "enum", SEC_OUTPUT, 0, options=OUTPUT_OPTS,
          help="Reboot required; changes pin profile (see PINMAP.md)"),
    Param("relay_hi", "Relays active-high", "bool", SEC_OUTPUT, 1),

    # Skid tuning (shown only when steer_type == 0)
    Param("mix_mode", "Mixer mode", "enum", SEC_SKID, 0, options=MIX_OPTS,
          depends_key="steer_type", depends_val=0),
    Param("outer_boost", "Outer-wheel boost", "float", SEC_SKID, 0.54, lo=0, hi=2, step=0.01,
          depends_key="steer_type", depends_val=0),
    Param("yaw_scale", "Yaw scale", "float", SEC_SKID, 0.50, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=0),
    Param("norm_power", "Normal power cap", "float", SEC_SKID, 0.40, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=0),
    Param("norm_spin", "Normal spin cap", "float", SEC_SKID, 0.53, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=0),
    Param("norm_blend", "Normal blend", "float", SEC_SKID, 0.20, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=0),
    Param("norm_turn", "Normal turn cap", "float", SEC_SKID, 0.55, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=0),
    Param("ramp_up", "Throttle ramp up", "float", SEC_SKID, 0.75, lo=0, hi=10, step=0.05,
          unit="s", depends_key="steer_type", depends_val=0),
    Param("ramp_dn", "Throttle ramp down", "float", SEC_SKID, 0.50, lo=0, hi=10, step=0.05,
          unit="s", depends_key="steer_type", depends_val=0),
    Param("yramp_up", "Yaw ramp up", "float", SEC_SKID, 0.30, lo=0, hi=10, step=0.05,
          unit="s", depends_key="steer_type", depends_val=0),
    Param("yramp_dn", "Yaw ramp down", "float", SEC_SKID, 0.20, lo=0, hi=10, step=0.05,
          unit="s", depends_key="steer_type", depends_val=0),

    # Ackermann tuning (shown only when steer_type == 1)
    Param("srv_ctr", "Servo center", "int", SEC_ACK, 1500, lo=500, hi=2500, unit="us",
          depends_key="steer_type", depends_val=1),
    Param("srv_min", "Servo min", "int", SEC_ACK, 1000, lo=500, hi=2500, unit="us",
          depends_key="steer_type", depends_val=1),
    Param("srv_max", "Servo max", "int", SEC_ACK, 2000, lo=500, hi=2500, unit="us",
          depends_key="steer_type", depends_val=1),
    Param("steer_rev", "Steering reverse", "bool", SEC_ACK, 0,
          depends_key="steer_type", depends_val=1),
    Param("ack_power", "Normal power", "float", SEC_ACK, 0.40, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=1),
    Param("ack_pld_pwr", "Payload power", "float", SEC_ACK, 1.00, lo=0, hi=1, step=0.01,
          depends_key="steer_type", depends_val=1),
    Param("ack_ramp_up", "Throttle ramp up", "float", SEC_ACK, 0.75, lo=0, hi=10, step=0.05,
          unit="s", depends_key="steer_type", depends_val=1),
    Param("ack_ramp_dn", "Throttle ramp down", "float", SEC_ACK, 0.50, lo=0, hi=10, step=0.05,
          unit="s", depends_key="steer_type", depends_val=1),
]

# Selector keys that require a reboot to take effect.
REBOOT_KEYS = {"steer_type", "tx_type", "output_mode"}

# Fast lookup
BY_KEY: dict[str, Param] = {p.key: p for p in PARAMETERS}


def by_section() -> dict[str, list[Param]]:
    """Group parameters by section, preserving declared order."""
    sections: dict[str, list[Param]] = {s: [] for s in SECTION_ORDER}
    for p in PARAMETERS:
        sections.setdefault(p.section, []).append(p)
    return {s: ps for s, ps in sections.items() if ps}


def defaults() -> dict[str, float | int]:
    """Return {key: default} for every parameter."""
    return {p.key: p.default for p in PARAMETERS}
