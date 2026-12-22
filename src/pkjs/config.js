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
        "type": "select",
        "messageKey": "SecondsMode",
        "label": "Show seconds (colour wipe)",
        "description": "\"With backlight/tap\" only shows seconds while the backlight is on or for a few seconds after you tap the watch, to save battery.",
        "defaultValue": "0",
        "options": [
          { "label": "Always off", "value": "0" },
          { "label": "Always on", "value": "1" },
          { "label": "With backlight/tap", "value": "2" }
        ]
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
