//https://github.com/pebble/clay

module.exports = [
  {
    "type": "heading",
    "defaultValue": "Watchface Settings"
  },
  {
    "type": "text",
    "defaultValue": "Customize your watchface appearance and preferences."
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Hands"
      },
      {
        "type": "text",
        "defaultValue": "Choose between transparent or plain hands (default: plain)"
      },
      {
        "type": "toggle",
        "messageKey": "transparent_hands_activate",
        "defaultValue": false,
        "label": "Activate transparent hands"
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Steps"
      },
      {
        "type": "text",
        "defaultValue": "De/Activate Steps information. You can also set your daily target (default : 5000)."
      },
      {
        "type": "toggle",
        "messageKey": "steps_activate",
        "defaultValue": true,
        "label": "Activate Steps View"
      },
      {
        "type": "input",
        "messageKey": "steps_target",
        "defaultValue": "5000",
        "label": "Daily steps target",
        "attributes": {
            "type": "number",
            "min": "1000",
            "max": "20000"
        }
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Heart Rate"
      },
      {
        "type": "text",
        "defaultValue": "De/Activate Heart Rate information. To set the maximum Heart Rate, you can set : <ul> <li> if you are a woman : 226 - your age </li> <li> if you are a man : 220 - your age </li> </ul>"
      },
      {
        "type": "toggle",
        "messageKey": "hrate_activate",
        "defaultValue": true,
        "label": "Activate Heart Rate View"
      },
      {
        "type": "input",
        "messageKey": "hrate_max",
        "defaultValue": "176",
        "label": "Maximum Heart Rate",
        "attributes": {
            "type": "number",
            "min": "120",
            "max": "230"
        }
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save Settings"
  }
];