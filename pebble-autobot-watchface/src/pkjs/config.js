module.exports = [
  { "type": "heading", "defaultValue": "Autobot Watchface" },
  {
    "type": "section",
    "items": [
      { "type": "heading", "defaultValue": "Tempest Weather Station" },
      { "type": "text", "defaultValue": "Get a personal access token at tempestwx.com → Settings → Data Authorizations. Your station ID is the number in the URL of your station page." },
      { "type": "input", "messageKey": "STATION_ID", "label": "Station ID", "attributes": { "type": "number", "placeholder": "12345" } },
      { "type": "input", "messageKey": "API_TOKEN", "label": "Personal access token", "attributes": { "type": "text", "placeholder": "xxxxxxxx-xxxx-..." } },
      {
        "type": "radiogroup", "messageKey": "UNITS", "label": "Units", "defaultValue": "imperial",
        "options": [ { "label": "°F / mph", "value": "imperial" }, { "label": "°C / km/h", "value": "metric" } ]
      }
    ]
  },
  { "type": "submit", "defaultValue": "Save" }
];
