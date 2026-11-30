"""
Log panel — scrollable text output of flash/configure progress.
TODO(next pass): implement; expose append(line) for the core modules to call.
"""


class LogPanel:
    def __init__(self) -> None:
        raise NotImplementedError("TODO: build scrollable log panel")

    def append(self, line: str) -> None:
        raise NotImplementedError("TODO: append line to log")
