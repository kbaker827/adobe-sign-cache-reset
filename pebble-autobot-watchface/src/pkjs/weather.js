// Turn a Tempest station observation into short strings for the watch.
function formatObservation(json, units) {
  var obs = json && json.obs && json.obs[0];
  if (!obs || obs.air_temperature === undefined) return null;
  var imperial = units !== 'metric';
  var temp = imperial ? obs.air_temperature * 9 / 5 + 32 : obs.air_temperature;
  var windMs = obs.wind_avg || 0;
  var wind = imperial ? windMs * 2.23694 : windMs * 3.6;
  return {
    TEMP: Math.round(temp) + '\u00B0',
    HUMIDITY: (obs.relative_humidity !== undefined ? Math.round(obs.relative_humidity) : '--') + '%',
    WIND: Math.round(wind) + (imperial ? 'mph' : 'kmh')
  };
}

module.exports = { formatObservation: formatObservation };
