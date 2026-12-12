"""Tests for the switch platform's YAML: the display and the purifier, pointing at the hub with mideai_id."""

from collections.abc import Callable
from pathlib import Path


def test_switches(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """Each switch finds the only hub and knows what it switches."""
    main_cpp = generate_main(component_config_path("switch.yaml"))

    assert "new(ac_display) mideai::MideaiSwitch();" in main_cpp
    assert "ac_display->set_parent(ac);" in main_cpp
    assert "ac_display->set_kind(mideai::SwitchKind::SWITCH_KIND_DISPLAY);" in main_cpp
    assert (
        "ac_purifier->set_kind(mideai::SwitchKind::SWITCH_KIND_PURIFIER);" in main_cpp
    )
    # The unit says what is on: nothing restored
    assert "SWITCH_RESTORE_DISABLED" in main_cpp
