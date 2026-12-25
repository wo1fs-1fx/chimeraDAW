// own red: the same page as in "tracks", in Red Chrome
await ready(); go('tracks'); await run(); await show({ loops: true, pane: 'editor' }); sel('SERPENT'); await drop(); sel('SERPENT'); await wait(4200); await moment(1, .06, .2); bye(); await wait(120); return done();
