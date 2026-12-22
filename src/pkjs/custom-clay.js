module.exports = function (minified) {
  var clayConfig = this;
  function sync() {
    var custom = String(clayConfig.getItemByMessageKey('ColorMode').get()) === '1';
    var secs = String(clayConfig.getItemByMessageKey('SecondsMode').get()) !== '0';
    ['bgColor', 'fgColor'].forEach(function (id) { var it = clayConfig.getItemById(id); if (custom) it.show(); else it.hide(); });
    ['wipeBgColor', 'wipeFgColor'].forEach(function (id) { var it = clayConfig.getItemById(id); if (custom && secs) it.show(); else it.hide(); });
  }
  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    clayConfig.getItemByMessageKey('ColorMode').on('change', sync);
    clayConfig.getItemByMessageKey('SecondsMode').on('change', sync);
    sync();
  });
};
