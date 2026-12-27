// What kind of sound each of LEVIATHAN's own is, and which music it is good for. The chips over the list of sounds go by it (levilist.js). A line is one kind first, always exactly one, and then the styles, the one it suits best in front.
// A sound that has no line here is in the list all the same: its kind goes by the group it stands in, and it is there for every style nobody asks for.
export const KINDS = ['Growl', 'Wobble', 'Reese', 'Stab', 'Dive', 'Sub', 'Horn', 'Lead', 'Keys', 'Pad', 'Effect'], STYLES = ['DnB', 'Dubstep', 'Riddim', 'Halftime'];
export const TAGS = {
  'Gulper': ['Growl', 'DnB', 'Dubstep'], 'Uneven Breath': ['Growl', 'DnB', 'Halftime'], 'Twisted Keel': ['Reese', 'DnB', 'Halftime'], 'Hornet Jar': ['Growl', 'DnB', 'Riddim'], 'Sea Legs': ['Dive', 'DnB', 'Halftime'],
  'Bilge Pump': ['Wobble', 'Dubstep', 'Halftime', 'DnB'], 'Black Tide': ['Wobble', 'Halftime', 'DnB'], 'Up the Rigging': ['Stab', 'DnB', 'Dubstep'], 'Rising Gill': ['Growl', 'DnB', 'Halftime'], 'Surfacing': ['Stab', 'DnB'],
  'Lead Weight': ['Dive', 'DnB', 'Halftime'], 'Salt Mouth': ['Growl', 'Dubstep', 'Riddim', 'DnB'], 'Long Fin': ['Reese', 'DnB', 'Halftime'], 'Falling Shout': ['Dive', 'DnB', 'Dubstep'], 'Knucklebone': ['Wobble', 'DnB', 'Halftime', 'Dubstep'],
  'Fog Signal': ['Horn', 'DnB', 'Halftime'], 'Kraken Pipe': ['Wobble', 'Riddim', 'Dubstep'], 'Held Under': ['Horn', 'Riddim', 'Dubstep'], 'Double Dive': ['Dive', 'DnB', 'Dubstep', 'Riddim'], 'Bone Reed': ['Horn', 'DnB', 'Halftime'],
  'Engine Below': ['Growl', 'DnB', 'Halftime'], 'Plain Anchor': ['Sub', 'DnB', 'Dubstep', 'Riddim', 'Halftime'], 'Drifting Saws': ['Reese', 'DnB', 'Halftime'], 'Anchor Chain': ['Reese', 'DnB', 'Halftime', 'Dubstep'],
  'Torchlight': ['Lead', 'DnB', 'Dubstep'], 'Storm Line': ['Lead', 'DnB', 'Dubstep'], 'Pebbles': ['Keys', 'DnB', 'Halftime'], 'Shell Bells': ['Keys', 'Halftime', 'DnB', 'Dubstep'],
  'Wreck Organ': ['Pad', 'Halftime', 'DnB'], 'Cold Lanterns': ['Pad', 'DnB', 'Halftime', 'Dubstep'], 'Under Ice': ['Pad', 'DnB', 'Halftime'], 'Harpoon': ['Effect', 'Dubstep', 'Riddim', 'DnB'],
  'Yawn': ['Growl', 'Halftime', 'DnB'], 'Gravel Throat': ['Growl', 'Halftime', 'DnB'], 'Six Nails': ['Stab', 'Halftime', 'Riddim', 'DnB'], 'Cellar Steps': ['Stab', 'Halftime', 'DnB'], 'Dog Yelp': ['Stab', 'DnB', 'Dubstep', 'Riddim'],
  'Slow Tear': ['Reese', 'Halftime', 'DnB'], 'Ripsaw': ['Reese', 'DnB', 'Halftime', 'Dubstep'], 'Chopping Block': ['Stab', 'DnB', 'Halftime', 'Dubstep'], 'Coal Reese': ['Reese', 'DnB', 'Halftime'], 'Rolling Grit': ['Reese', 'DnB'],
  'Wet Cement': ['Reese', 'DnB', 'Halftime'], 'Rat Trap': ['Stab', 'DnB'], 'Flat Tire': ['Wobble', 'Riddim', 'Dubstep'], 'Rust Chop': ['Wobble', 'Riddim', 'Dubstep'], 'Iron Duck': ['Growl', 'Riddim', 'Dubstep'],
  'Grave Shovel': ['Dive', 'Riddim', 'Dubstep', 'Halftime'], 'Machine Cough': ['Wobble', 'Riddim', 'Dubstep'], 'Chain Gang': ['Wobble', 'Riddim', 'Dubstep'], 'Broken Elevator': ['Dive', 'Riddim', 'Dubstep'],
  'Swamp Gurgle': ['Growl', 'Riddim', 'Dubstep', 'Halftime'], 'Bulldog': ['Growl', 'Dubstep', 'Riddim', 'Halftime'], 'Long Jaw': ['Wobble', 'Dubstep', 'Halftime', 'Riddim'], 'Old Habit': ['Wobble', 'Dubstep', 'Halftime'],
  'Priest': ['Growl', 'Dubstep', 'Halftime'], 'Swallowed Words': ['Growl', 'Dubstep', 'Halftime', 'DnB'], 'Concrete Sub': ['Sub', 'Riddim', 'Dubstep', 'Halftime', 'DnB'], 'Dread Horn': ['Horn', 'Dubstep', 'Riddim', 'Halftime'],
  'Hollow Siren': ['Lead', 'Halftime', 'DnB', 'Dubstep'], 'Far Kettle': ['Lead', 'Halftime', 'DnB'], 'Old Radiator': ['Keys', 'Halftime', 'DnB'], 'Drain Talk': ['Keys', 'Halftime', 'Riddim', 'DnB'],
  'Cold Floor': ['Pad', 'Halftime', 'DnB', 'Dubstep'], 'Grey Wall': ['Pad', 'Halftime', 'Dubstep', 'DnB'], 'Attic Dust': ['Pad', 'Halftime', 'Dubstep', 'DnB'],
  'Rising Damp': ['Effect', 'DnB', 'Halftime', 'Dubstep', 'Riddim'], 'Dust Devil': ['Effect', 'Halftime', 'DnB', 'Riddim'], 'Dust Wall': ['Effect', 'Halftime', 'DnB', 'Dubstep'],
};
const GROUP = { Bass: 'Growl', Leads: 'Lead', Keys: 'Keys', Pads: 'Pad', Effects: 'Effect' }, NONE = Object.freeze([]);
export const kindOf = (name, group) => TAGS[name]?.[0] ?? GROUP[group] ?? '', stylesOf = name => TAGS[name]?.slice(1) ?? NONE;
