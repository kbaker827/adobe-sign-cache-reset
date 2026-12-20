var Clay = require('pebble-clay');
var clayConfig = require('./config');
var formatObservation = require('./weather').formatObservation;
new Clay(clayConfig);
var localSettings = require('./local-settings');

// Settings page values win; anything left blank there falls back to local-settings.js
function getSettings() {
  var clay = {};
  try { clay = JSON.parse(localStorage.getItem('clay-settings')) || {}; } catch (e) {}
  return {
    STATION_ID: clay.STATION_ID || localSettings.STATION_ID,
    API_TOKEN: clay.API_TOKEN || localSettings.API_TOKEN,
    UNITS: clay.UNITS || localSettings.UNITS
  };
}

function fetchWeather() {
  var s = getSettings();
  if (!s.STATION_ID || !s.API_TOKEN) {
    Pebble.sendAppMessage({ TEMP: 'SET', HUMIDITY: 'UP', WIND: '' });
    return;
  }
  var url = 'https://swd.weatherflow.com/swd/rest/observations/station/' +
    encodeURIComponent(s.STATION_ID) + '?token=' + encodeURIComponent(s.API_TOKEN);
  var xhr = new XMLHttpRequest();
  xhr.onload = function () {
    var data = null;
    try { data = formatObservation(JSON.parse(this.responseText), s.UNITS); } catch (e) {}
    if (!data) { console.log('Tempest: bad response ' + this.status); return; }
    Pebble.sendAppMessage(data);
  };
  xhr.onerror = function () { console.log('Tempest: request failed'); };
  xhr.open('GET', url);
  xhr.send();
}

Pebble.addEventListener('ready', fetchWeather);
Pebble.addEventListener('appmessage', function (e) {
  if (e.payload.REQUEST_WEATHER !== undefined) fetchWeather();
});
// Clay saves settings on close; refetch shortly after
Pebble.addEventListener('webviewclosed', function () { setTimeout(fetchWeather, 500); });
