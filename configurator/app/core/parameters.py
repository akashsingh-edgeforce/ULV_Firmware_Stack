"""
Parameter schema — the single source of truth shared with the firmware.

Each parameter is one dict. The UI auto-generates a field from it, and the
serial layer reads the NVS `key` from it. The `key` MUST match the key the
firmware's config_store registers (see ../../docs/SERIAL_PROTOCOL.md).

Adding a parameter later = append one dict here + register the same key in the
firmware's config_store. Example entry (shape only):

    {
        "key": "rover_width",   # NVS key (contract with firmware)
        "label": "Rover width",
        "type": "int32",        # int32 | uint16 | uint8 | float | enum
        "unit": "mm",
        "min": 200, "max": 2000,
        "default": 450,
        "section": "physical",  # UI grouping
        "options": None,        # or [(value, label), ...] for enum/dropdown
    }

TODO(next pass): populate PARAMETERS once the parameter list is finalized.
"""

# Ordered list of configurable parameters. Empty until the set is frozen.
PARAMETERS: list[dict] = []


def by_section() -> dict[str, list[dict]]:
    """Group parameters by their UI section, preserving order."""
    sections: dict[str, list[dict]] = {}
    for p in PARAMETERS:
        sections.setdefault(p.get("section", "general"), []).append(p)
    return sections
