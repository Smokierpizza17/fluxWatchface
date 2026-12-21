module.exports = [
  { "type": "heading", "defaultValue": "Flux settings" },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Colours" },
      {
        "type": "select",
        "messageKey": "ColorMode",
        "label": "Colour scheme",
        "defaultValue": "0",
        "options": [
          { "label": "Changes every hour", "value": "0" },
          { "label": "Custom", "value": "1" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "ShowSeconds",
        "label": "Show seconds (colour wipe)",
        "defaultValue": false
      },
      {
        "type": "color",
        "id": "bgColor",
        "messageKey": "BackgroundColor",
        "label": "Colour A: background",
        "defaultValue": "0x000000"
      },
      {
        "type": "color",
        "id": "fgColor",
        "messageKey": "ForegroundColor",
        "label": "Colour A: foreground",
        "defaultValue": "0xFFFFFF"
      },
      {
        "type": "color",
        "id": "wipeBgColor",
        "messageKey": "WipeBackgroundColor",
        "label": "Colour B: background",
        "defaultValue": "0xFFFFFF"
      },
      {
        "type": "color",
        "id": "wipeFgColor",
        "messageKey": "WipeForegroundColor",
        "label": "Colour B: foreground",
        "defaultValue": "0x000000"
      }
    ]
  },
  { "type": "submit", "defaultValue": "Save" }
];
