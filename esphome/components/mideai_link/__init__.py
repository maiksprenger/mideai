# The device layer's core: talks to the unit through the bytes and the time it is given. Plain C++ with no
# ESPHome headers except the frame reader. It has no YAML of its own and is loaded by mideai. See
# docs/ARCHITECTURE.md and docs/DECISIONS.md (D-018, D-020).
CODEOWNERS = ["@maiksprenger"]
DOMAIN = "mideai_link"
AUTO_LOAD = ["mideai_protocol"]
