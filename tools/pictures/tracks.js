// own clean: the demo in its drop: the transport and the display, the inspector, the tracks in colors, the piano roll of SERPENT, the samples
await ready(); go('tracks'); await run(); await show({ loops: true, pane: 'editor' }); sel('SERPENT'); await drop(); sel('SERPENT'); await wait(4200); bye(); await wait(600); return done();
