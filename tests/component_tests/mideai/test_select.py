"""Tests for the select platform's YAML: the vane positions, pointing at the hub with mideai_id."""

from collections.abc import Callable
from pathlib import Path


def test_vane_selects(
    generate_main: Callable[[str | Path], str],
    component_config_path: Callable[[str], Path],
) -> None:
    """Each select finds the only hub, knows its axis, and beeps only when asked to."""
    main_cpp = generate_main(component_config_path("select.yaml"))

    assert "new(ac_vertical) mideai::MideaiVaneSelect();" in main_cpp
    assert "ac_vertical->set_parent(ac);" in main_cpp
    assert "ac_vertical->set_axis(mideai::VaneAxis::VANE_AXIS_VERTICAL);" in main_cpp
    assert (
        "ac_horizontal->set_axis(mideai::VaneAxis::VANE_AXIS_HORIZONTAL);" in main_cpp
    )
    assert "ac_vertical->set_beeper(false);" in main_cpp
    assert "ac_horizontal->set_beeper(true);" in main_cpp
