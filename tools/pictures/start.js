// own clean: the sheet a song begins with, with four songs that were open last
await ready(); await run(); for (const [t, n] of [['Dubstep', 'Glass House'], ['Techno', 'Night Shift'], ['Hip-Hop', 'Paper Moth'], ['Drum and Bass', 'Iron Orchard']]) { act('newSong'); await wait(500); await pick(t); await wait(1800); M.say({ c: 'title', v: n }); await wait(700); }
await show({ loops: true, pane: 'editor' }); act('fit'); await wait(2500); act('newSong'); await wait(900); document.activeElement?.blur?.(); bye(); await wait(500); return done(words().slice(0, 400));
