module.exports = [
  {
    "type": "heading",
    "defaultValue": "Settings"
  },
  {
    "type": "text",
    "defaultValue": "Light or dark, how are you feeling?"
  },
  {
    "type": "section",
    "items": [
      {
          "type": "heading",
          "defaultValue": "Theme"
      },
      {
        "type": "toggle",
        "messageKey": "DarkTheme",
        "label": "I feel dark today",
        "defaultValue": true
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "CHANGE THEME"
  }
];