// The places in a song that its last three remixes were made of, whichever page they were made on, so that the next one can be made of others (remix.js: beside, was). Without this three of four
// remixes in a row would share one of their two drops, for the best place in a song is always the same one. They are kept with the remixes themselves (remixer.js: PAST), and read back when a song is opened
const LAST = new Map(), name = b => b?.songs?.[0]?.n ?? '', fits = at => Array.isArray(at) && at.length === 2 && at.every(Number.isFinite);
// One that is turned at a dial is still the same one, and so is another version of it: it has the same places
const put = (k, id, at) => { const l = LAST.get(k) ?? [], n = l.findIndex(q => q[0] === id), i = n < 0 && l[0]?.[1].join() === at.join() ? 0 : n; LAST.set(k, i >= 0 ? l.with(i, [id, at]) : [[id, at], ...l].slice(0, 3)); };
// b: the song. id: which remix. What comes back is for its place in the row. Only a remix for the floor is made of places, the others go through all of the song
export const wore = (b, id, st, S) => { if (st.form !== 'floor' || !S?.hooks) return null; const at = [S.hooks.a, S.hooks.b]; put(name(b), id, at); return at; };
export const worn = b => (LAST.get(name(b)) ?? []).flatMap(q => q[1]);
// l: [[which remix, its places], …], the oldest first
export const wear = (b, l) => { const k = name(b); if (!LAST.has(k)) for (const [id, at] of l) if (fits(at)) put(k, id, at); };
