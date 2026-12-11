# The device layer's ESPHome shell (D-020): the hub component that owns the UART and drives mideai_link. Its YAML
# schema comes with the configuration layer.
CODEOWNERS = ["@maiksprenger"]
DOMAIN = "mideai"
DEPENDENCIES = ["uart"]
AUTO_LOAD = ["mideai_protocol", "mideai_link"]
