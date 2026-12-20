// All written content. Facts and dates are drafts awaiting a full fact-check
// (see docs/CONCEPT.md, Accuracy). Dates appear only in the Archive Index.
#include <stddef.h>
#include "text.h"

const char *STORY_OPEN[] = {
    "Everyone says the music is better now. ARIA writes a new song for you every morning.",
    "Nobody hums anything any more.",
    "Grandad has gone quiet, and the family is clearing out his shed.",
    "Most of it is going to the tip. You keep one box.",
    "Tapes. Floppy disks. A Game Boy. Cartridges. Cables. A stack of zines called NOISE FLOOR.",
    "Taped to the lid, in Grandad's handwriting: \"Start at the beginning. Listen properly.\"",
    NULL
};

const char *LAB_REVEAL[] = {
    "Under the workbench, a prototype with a crank on the side.",
    "There's a small label on the case.",
    "SYNTH CENTRIC.",
    "The zines. The cartridges. The little music toys on the shelf. They were all his.",
    "Grandad made instruments. And he never finished this one.",
    NULL
};

const char *LESSON[] = {
    "[Voice memo] If you've got this far, you've heard the whole story.",
    "These days anyone can prompt a hit record. That's fine. That was never the point.",
    "The point is the listening. Thinking about why a sound makes you feel something.",
    "And the joy of making it yourself, badly at first, then a bit less badly.",
    "Savour that. Nobody can do it for you. Love, Grandad.",
    NULL
};

const char *CREDITS[] = {
    "THE ARCHIVE",
    "A Synth Centric game",
    "",
    "Concept and direction",
    "Dan Schwebel",
    "",
    "Design, code and pixel art",
    "Dan Schwebel with Claude",
    "",
    "Built with BlocksDS",
    "Font: Silkscreen (OFL)",
    "",
    "In memory of every machine",
    "that made a new sound,",
    "and every person who",
    "stopped to listen to it.",
    "",
    "The last page of Noise Floor",
    "is yours.",
    NULL
};

const char *NOTEBOOK_PROMPTS[] = {
    "Record the keynote sound of your street: the background you stop noticing.",
    "Find a soundmark: a sound that belongs to one place only.",
    "Record something that only happens at dawn.",
    "Record a sound you would miss if it disappeared.",
    "Stand still for a minute. Record the quietest thing you can hear.",
    "Record a machine that hums. Fridges count.",
    NULL
};

const RoomText ROOMS[NROOMS] = {
// 0 ---------------------------------------------------------------- SIGNALS
{
    "SIGNALS", "A MUSEUM TICKET", "PITCH + NOTES AS DATA",
    { 0x1a1410, 0x5a3a22, 0xb08a5a, 0xefe3c8 }, 0xb08a5a,
    {
        "A ticket to the town museum. On the back: \"Room 1. Before tape, there was electricity.\"",
        "Thaddeus Cahill's Telharmonium sent music down telephone lines. It weighed about two hundred tonnes.",
        "Leon Theremin built an instrument you play without touching it. Clara Rockmore made it sing.",
        "Player pianos read music from holes punched in paper rolls. Notes as data, long before computers.",
        "Wave your stylus near the antenna. Then punch a melody into the roll and feed it through.",
        NULL
    },
    { "PLAY THE ETHER (HOLD IT)", "PUNCH 4 HOLES IN THE ROLL", "FEED THE ROLL" },
    "SOUND FROM THIN AIR",
    {
        "The first electronic instruments were enormous, strange and beautiful. Cahill's Telharmonium filled a building and piped music to subscribers over the phone. Leon Theremin's instrument used two antennas: one hand set the pitch, the other the volume, and you never touched it. Clara Rockmore turned it into a concert instrument.",
        "Maurice Martenot's ondes Martenot gave composers a voice that slid between notes. Laurens Hammond's organ used spinning tonewheels. At Bell Labs, Homer Dudley's vocoder split a voice into bands of sound. And the humble player piano roll stored music as holes in paper: a piano roll, the same name your DAW still uses.",
        NULL
    },
    { "1897|Telharmonium patented|Thaddeus Cahill", "1920|Theremin|Leon Theremin, Clara Rockmore",
      "1928|Ondes Martenot|Maurice Martenot", "1935|Hammond organ|Laurens Hammond",
      "1930s|Vocoder at Bell Labs|Homer Dudley", "1900s|Player piano rolls|", NULL }
},
// 1 ---------------------------------------------------------------- TAPE
{
    "TAPE", "A REEL OF TAPE", "CLIPS + LOOPS",
    { 0x2b2a28, 0x7a756d, 0xc9b99a, 0xf2ecdf }, 0xc9b99a,
    {
        "A reel of tape. Grandad's label says: \"Cut it. Turn it round. Play it again.\"",
        "In Paris, Pierre Schaeffer recorded trains, bells and pans, then cut them into music. He called it musique concrete.",
        "Les Paul layered recording on recording. That is where overdubbing comes from.",
        "At the BBC Radiophonic Workshop, Daphne Oram and Delia Derbyshire built whole worlds from tape. Delia made the Doctor Who theme.",
        "This is Grandad's tape. Cut it into pieces, reverse one, change the speed. Make a loop.",
        NULL
    },
    { "CUT THE TAPE 3 TIMES", "REVERSE A PIECE", "CHANGE THE SPEED" },
    "CUT, SPLICE, REPEAT",
    {
        "After the war, magnetic tape changed everything: you could record a sound, cut it with a razor, stick it back together in any order, play it backwards or faster. Pierre Schaeffer's musique concrete made music from recorded noise. In Cologne, Karlheinz Stockhausen built pieces from pure electronic tones. Bebe and Louis Barron scored Forbidden Planet entirely with electronic sound.",
        "In London, the BBC Radiophonic Workshop made sound for radio and TV. Daphne Oram helped found it and later drew sound onto film. Delia Derbyshire realised the Doctor Who theme by hand, note by note, from tape. Meanwhile computers began to sing: Australia's CSIRAC played music in the early 1950s, and Max Mathews wrote MUSIC at Bell Labs. Every clip and loop in your DAW starts here.",
        NULL
    },
    { "1948|Musique concrete|Pierre Schaeffer, Pierre Henry", "1950s|Multitrack overdubbing|Les Paul",
      "1951|CSIRAC plays music|CSIRAC team, Geoff Hill", "1956|Forbidden Planet score|Bebe and Louis Barron",
      "1957|MUSIC program|Max Mathews", "1958|BBC Radiophonic Workshop|Daphne Oram, Desmond Briscoe",
      "1963|Doctor Who theme|Delia Derbyshire, Ron Grainer", "1963|Mellotron|" }
},
// 2 ---------------------------------------------------------------- LISTENING
{
    "LISTENING", "A FIELD RECORDER", "RECORDING",
    { 0x2e2a24, 0x56616b, 0x8aa070, 0xdfe7ea }, 0x8aa070,
    {
        "A small recorder, worn smooth. A note inside: \"Before you make a sound, listen to the ones already here.\"",
        "John Cage wrote a piece where the performer plays nothing for four minutes and thirty-three seconds. The music is whatever you hear.",
        "R. Murray Schafer called the sound of a place its soundscape. Hildegard Westerkamp led soundwalks: walking just to listen.",
        "Pauline Oliveros practised Deep Listening, hearing everything at once, even your own breath.",
        "Record three sounds with the microphone. If it's quiet, Grandad left his own recordings.",
        NULL
    },
    { "RECORD THE BIRDS", "RECORD THE GATE", "RECORD THE RAIN" },
    "STOP. LISTEN.",
    {
        "John Cage's 4'33\" asks an audience to sit and listen to the room. Alvin Lucier recorded his voice, played it back into a room and re-recorded it again and again, until only the room's own resonance was left. Luc Ferrari made a whole piece from a morning on a fishing beach.",
        "R. Murray Schafer and the World Soundscape Project listened to whole towns and gave us words for it: the keynote sound you stop noticing, the soundmark that belongs to one place. Hildegard Westerkamp led soundwalks. Pauline Oliveros taught Deep Listening. Bernie Krause recorded whole habitats, every creature in its own band. Your field notebook is open now. Use it anywhere.",
        NULL
    },
    { "1952|4'33\"|John Cage", "1969|I Am Sitting in a Room|Alvin Lucier",
      "1970|Presque rien No. 1|Luc Ferrari", "1970s|World Soundscape Project|R. Murray Schafer, Hildegard Westerkamp",
      "1977|The Tuning of the World|R. Murray Schafer", "1989|Deep Listening|Pauline Oliveros",
      "1980s|Habitat recording|Bernie Krause", NULL }
},
// 3 ---------------------------------------------------------------- PATCH
{
    "PATCH", "A PATCH CABLE", "SYNTHESIS",
    { 0x3b2a1e, 0xc4572a, 0xd9a531, 0xf3ead2 }, 0xd9a531,
    {
        "A coiled patch cable. Grandad's tag: \"Plug one thing into another and see what happens.\"",
        "Bob Moog and Don Buchla built synthesizers from modules: oscillators make a tone, filters shape it, amplifiers shape its volume.",
        "Wendy Carlos played Bach on a Moog and the world heard what a synthesizer could do. Suzanne Ciani made a Buchla talk.",
        "Nothing makes a sound until you patch it. Connect oscillator to filter to amplifier.",
        "The sequencer sends two signals: CV says which note, GATE says when. Patch CV to the oscillator and GATE to the envelope, then the envelope to the amplifier.",
        "Tap an output, then an input, to connect them. Tap a jack again to pull its cable out.",
        NULL
    },
    { "PATCH VCO > VCF > VCA", "PATCH SEQ CV + GATE + ENV", "SWEEP THE FILTER" },
    "A WALL OF KNOBS",
    {
        "Voltage control was the big idea: a voltage could set the pitch, the brightness or the loudness of a sound, so one module could play another. Bob Moog's modular systems on the east coast of America and Don Buchla's in San Francisco took different paths. Morton Subotnick's Silver Apples of the Moon was made on a Buchla. Wendy Carlos's Switched-On Bach made the Moog famous.",
        "Then synths shrank. The Minimoog, the EMS VCS3 and the ARP 2600 put a studio in a box. Eliane Radigue made long, slow drones on an ARP. Kraftwerk made electronic pop. The Prophet-5 could remember its sounds. And in arcades, Pong beeped and Space Invaders marched to four notes that sped up as you lost.",
        NULL
    },
    { "1964|Moog modular|Bob Moog", "1963|Buchla modular|Don Buchla",
      "1967|Silver Apples of the Moon|Morton Subotnick", "1968|Switched-On Bach|Wendy Carlos",
      "1970|Minimoog|Moog Music", "1974|Autobahn|Kraftwerk",
      "1978|Prophet-5|Dave Smith, Sequential", "1978|Space Invaders|Tomohiro Nishikado" }
},
// 4 ---------------------------------------------------------------- SOUND SYSTEM
{
    "SOUND SYSTEM", "A DUB PLATE", "MIXER + SENDS",
    { 0x111111, 0xc8312b, 0x2f8f4e, 0xe5b53a }, 0xc8312b,
    {
        "A heavy dub plate in a paper sleeve. Grandad wrote: \"The mixing desk is an instrument.\"",
        "In Jamaica, King Tubby and Lee \"Scratch\" Perry pulled tracks apart on the desk: drop the drums, throw the guitar into echo, bring the bass back in.",
        "In the Bronx, DJ Kool Herc used two copies of a record to stretch the break for dancers.",
        "Here's a riddim. Mute a channel and bring it back. Throw echo on the skank. Then try the crossfader.",
        NULL
    },
    { "DROP A CHANNEL OUT + BACK", "THROW ECHO ON THE SKANK", "MOVE THE CROSSFADER" },
    "THE DESK IS THE INSTRUMENT",
    {
        "Jamaican sound systems were giant mobile speaker stacks. Engineers like King Tubby and Lee \"Scratch\" Perry made dub: versions of songs rebuilt live on the desk, with parts muted, echoed and drenched in spring reverb. Every mute button, send knob and fader in your DAW is a dub tool.",
        "In New York, DJ Kool Herc noticed dancers loved the drum breaks, so he looped them with two turntables. Grand Wizzard Theodore discovered the scratch. Grandmaster Flash refined the mix. The Technics SL-1200 became the DJ's turntable. And the TASCAM Portastudio put a four-track recorder on a bedroom desk.",
        NULL
    },
    { "1970s|Dub|King Tubby, Lee \"Scratch\" Perry", "1973|Breakbeat parties in the Bronx|DJ Kool Herc",
      "1972|Technics SL-1200|Technics", "1970s|The scratch|Grand Wizzard Theodore",
      "1970s|Quick mix theory|Grandmaster Flash", "1979|TASCAM Portastudio|TASCAM", NULL }
},
// 5 ---------------------------------------------------------------- RHYTHM MACHINES
{
    "RHYTHM MACHINES", "A STEP CARD", "STEP SEQUENCING",
    { 0x121212, 0xf08a2c, 0x6fe08a, 0xefe6d2 }, 0xf08a2c,
    {
        "A card with sixteen squares, some coloured in. \"Light the steps,\" says Grandad.",
        "Ikutaro Kakehashi's Roland made the TR-808 drum machine and the TB-303 bass line. They flopped at first, then changed dance music forever.",
        "In Sydney, Peter Vogel and Kim Ryrie built the Fairlight, a computer that could sample any sound.",
        "Program a kick and snare, add hats, then switch on the three-voice chip below.",
        NULL
    },
    { "PROGRAM A KICK + SNARE", "ADD HI-HATS", "TURN ON THE CHIP ARPEGGIO" },
    "SIXTEEN STEPS",
    {
        "Drum machines turned rhythm into a grid of sixteen steps. Roland's CR-78 could be programmed; the TR-808 and the TB-303 sounded nothing like real instruments, which is exactly why producers loved them. Roger Linn's LM-1 used digital recordings of real drums. The Fairlight CMI, built in Sydney, brought sampling into studios.",
        "At home, the Commodore 64's SID chip, designed by Bob Yannes, had just three voices. Composers like Rob Hubbard and Martin Galway faked full chords by flicking between notes very fast: the arpeggio. Your step sequencer is that grid.",
        NULL
    },
    { "1978|CR-78|Roland", "1979|Fairlight CMI|Peter Vogel, Kim Ryrie",
      "1980|TR-808|Roland, Ikutaro Kakehashi", "1980|LM-1 Drum Computer|Roger Linn",
      "1981|TB-303|Roland", "1982|Commodore 64 SID chip|Bob Yannes",
      "1980s|C64 music|Rob Hubbard, Martin Galway", NULL }
},
// 6 ---------------------------------------------------------------- MIDI
{
    "MIDI", "A MIDI CABLE", "PIANO ROLL + TRACKS",
    { 0x141a3d, 0x2f6bff, 0xff4fa3, 0xf7f5ff }, 0xff4fa3,
    {
        "A cable with five pins. Grandad's tag: \"One language for every machine.\"",
        "Dave Smith and Ikutaro Kakehashi helped agree MIDI, so synths from different makers could talk to each other.",
        "Yamaha's DX7 used FM synthesis, discovered by John Chowning. Computers like the Atari ST had MIDI built in.",
        "The piano roll came back, on a screen. Write a melody: tap the grid to place notes.",
        NULL
    },
    { "WRITE 8 NOTES", "USE 4 DIFFERENT PITCHES", "LET IT LOOP TWICE" },
    "ONE CABLE",
    {
        "MIDI is a language, not a sound: it sends which note, how hard and when. Once Roland, Sequential, Yamaha and others agreed on it, one keyboard could play a whole studio. The Yamaha DX7 sold in huge numbers with FM synthesis, licensed from John Chowning's research at Stanford.",
        "The Atari ST had MIDI ports built in, and software like Steinberg's Cubase gave us the arrange window: tracks running left to right. Miller Puckette's Max let people patch software like a modular synth. On the NES, Koji Kondo wrote Super Mario Bros. with five tiny channels.",
        NULL
    },
    { "1983|MIDI|Dave Smith, Ikutaro Kakehashi", "1983|Yamaha DX7|Yamaha, John Chowning",
      "1985|Atari ST|Atari", "1985|Super Mario Bros. music|Koji Kondo",
      "1989|Cubase|Steinberg, Karl Steinberg", "1980s|Max|Miller Puckette", NULL }
},
// 7 ---------------------------------------------------------------- SAMPLER
{
    "SAMPLER", "A FLOPPY OF BREAKS", "SAMPLING",
    { 0x2c2b29, 0x8b8780, 0xe0342c, 0xc9c4bb }, 0xe0342c,
    {
        "A floppy disk labelled BREAKS in marker. \"Dig. Chop. Flip it.\"",
        "Samplers like the SP-1200 and Akai's MPC, designed with Roger Linn, put sixteen pads under your fingers.",
        "Hip-hop producers chopped records into new music. Chicago made acid house; Detroit made techno.",
        "Chop the loop across the pads and play them. Then switch on REC and record a pattern.",
        NULL
    },
    { "PLAY 8 PAD HITS", "CHANGE THE CHOP", "RECORD A PATTERN (4 HITS)" },
    "DIG. CHOP. FLIP IT.",
    {
        "Samplers record a sound and play it back from a key or a pad. The E-mu Emulator and Akai's S900 made it affordable; the E-mu SP-1200 and Akai MPC60 became the sound of hip-hop, with their crunchy grit and pads you could finger-drum on.",
        "Phuture's Acid Tracks bent a TB-303 into acid house. Juan Atkins, Derrick May and Kevin Saunderson built Detroit techno. Then the law caught up: after a 1991 court case over a Biz Markie record, samples had to be cleared. Every sampler in your DAW owes these pads.",
        NULL
    },
    { "1981|Emulator|E-mu Systems", "1986|S900|Akai", "1987|SP-1200|E-mu Systems",
      "1988|MPC60|Akai, Roger Linn", "1987|Acid Tracks|Phuture, DJ Pierre",
      "1980s|Detroit techno|Juan Atkins, Derrick May, Kevin Saunderson", "1991|Sample clearance case|Biz Markie", NULL }
},
// 8 ---------------------------------------------------------------- TRACKER
{
    "TRACKER", "AN AMIGA DISK", "PATTERNS AS TEXT",
    { 0x0b1a4a, 0xd43a9a, 0x19c3d6, 0xf4f4f4 }, 0x19c3d6,
    {
        "An Amiga disk with a hand-drawn label. \"Rows scroll up. Write fast.\"",
        "Karsten Obarski's Ultimate Soundtracker turned music into columns of notes and numbers on the Amiga.",
        "The demoscene used trackers to make music for tiny programs that showed off what computers could do.",
        "Use the D-pad to move, A to place a note, X and Y to change it, B to erase. START plays.",
        NULL
    },
    { "ENTER 8 NOTES", "USE ALL 3 CHANNELS", "PLAY THE PATTERN" },
    "ROWS OF HEX",
    {
        "A tracker shows music as a spreadsheet that scrolls upward: each row is a moment, each column a channel, each cell a note, an instrument and an effect. Ultimate Soundtracker on the Amiga used four channels and MOD files, and ProTracker became the standard. The demoscene made it an art.",
        "On PCs came Scream Tracker, FastTracker 2 and Impulse Tracker. The Super Nintendo played sampled instruments too, and Mario Paint let anyone compose with stamps. Trackers never died: they live on in handhelds and in Renoise today.",
        NULL
    },
    { "1987|Ultimate Soundtracker|Karsten Obarski", "1990|ProTracker|Amiga community",
      "1990|Super Nintendo sound|Nintendo, Sony", "1992|Mario Paint composer|Nintendo",
      "1994|FastTracker 2|Triton", "1995|Impulse Tracker|Jeffrey Lim", NULL }
},
// 9 ---------------------------------------------------------------- GENERATIVE
{
    "GENERATIVE", "A CASSETTE OF LOOPS", "RULES + PROBABILITY",
    { 0x2a2440, 0x8d93c9, 0xc6b4e0, 0xf6d7c3 }, 0xc6b4e0,
    {
        "A cassette marked LOOPS OF DIFFERENT LENGTHS. Grandad: \"Write rules, not notes.\"",
        "Terry Riley's In C gave players short phrases and let them move on whenever they liked. Steve Reich let two tape loops drift out of step.",
        "Brian Eno made Music for Airports from tape loops of different lengths. It never quite repeats.",
        "Laurie Spiegel's Music Mouse let the computer handle harmony while you steered.",
        "Set the chance and drift, then sit back and listen for half a minute.",
        NULL
    },
    { "SET THE CHANCE", "SET THE DRIFT", "LISTEN FOR 30 SECONDS" },
    "NEVER THE SAME TWICE",
    {
        "Generative music is music made by a system. Terry Riley's In C and Steve Reich's phasing tape loops set processes running. Iannis Xenakis used maths and probability. Brian Eno's Discreet Music and Music for Airports used loops of different lengths, so their patterns kept shifting against each other.",
        "Laurie Spiegel's Music Mouse made the computer an intelligent instrument. Csound and SuperCollider let people compose with code. SSEYO's Koan powered Eno's Generative Music 1, released on floppy disk. In games, LucasArts' iMUSE made music react to the player. This is the heart of Grandad's archive.",
        NULL
    },
    { "1964|In C|Terry Riley", "1965|It's Gonna Rain|Steve Reich", "1975|Discreet Music|Brian Eno",
      "1978|Music for Airports|Brian Eno", "1986|Music Mouse|Laurie Spiegel",
      "1991|iMUSE|Michael Land, Peter McConnell", "1996|Generative Music 1|Brian Eno, SSEYO", "1996|SuperCollider|James McCartney" }
},
// 10 --------------------------------------------------------------- STUDIO
{
    "STUDIO", "A CD-R", "MIXER + AUTOMATION",
    { 0x26282a, 0x2a9d8f, 0xf2a93b, 0xd8cfbd }, 0x2a9d8f,
    {
        "A CD-R in a slim case. Grandad wrote MIXDOWN on it.",
        "Pro Tools moved the tape machine into a computer: waveforms you could see, cut and move.",
        "Plug-ins put effects inside the software. Auto-Tune was made to fix pitch, then Cher's Believe made it a sound.",
        "Here's a song built from your earlier rooms. Balance the faders, add an insert and play it through.",
        NULL
    },
    { "BALANCE THE FADERS", "ADD AN INSERT", "PLAY THE SONG THROUGH" },
    "THE BIG ROOM",
    {
        "Digidesign's Pro Tools put multitrack recording on a computer, with waveforms on screen and edits you could undo. Steinberg's VST let small companies make plug-in effects and instruments. Propellerhead's ReBirth put an 808 and two 303s on a PC.",
        "Antares Auto-Tune was designed to correct pitch; on Cher's Believe it became an effect everyone wanted. MP3 shrank music into files, then Napster shared them. On PlayStation, Wipeout had a dance soundtrack and PaRappa the Rapper made rhythm a game. On Game Boy, Oliver Wittchow's Nanoloop made a handheld into an instrument.",
        NULL
    },
    { "1991|Pro Tools|Digidesign", "1996|VST plug-ins|Steinberg", "1997|Auto-Tune|Andy Hildebrand, Antares",
      "1998|Believe|Cher", "1997|ReBirth RB-338|Propellerhead",
      "1999|Napster|Shawn Fanning", "1996|PaRappa the Rapper|Masaya Matsuura", "1998|Nanoloop|Oliver Wittchow" }
},
// 11 --------------------------------------------------------------- SOFTWARE
{
    "SOFTWARE", "A USB STICK", "CLIPS + SCENES",
    { 0x151515, 0x6b7a2a, 0xb5d334, 0xc7ccd1 }, 0xb5d334,
    {
        "A USB stick on a lanyard. Grandad's note: \"It all fits in a laptop now. Even the cables.\"",
        "Reason drew a rack of gear you could flip round to patch cables. Ableton Live launched clips like a DJ.",
        "On Game Boy, Little Sound DJ became a real instrument. On the DS, Toshio Iwai's Electroplankton turned music into play.",
        "Launch three clips, launch a scene, then patch the rack.",
        NULL
    },
    { "LAUNCH 3 CLIPS", "LAUNCH A SCENE", "PATCH THE RACK" },
    "IT ALL FITS IN A LAPTOP",
    {
        "Propellerhead's Reason showed a rack of virtual gear with cables on the back. Ableton Live, from Gerhard Behles and Robert Henke, added a grid of clips you could launch live. FL Studio, Renoise and GarageBand put production on every computer. Serato and Final Scratch let DJs play files with real turntables.",
        "The Monome's grid of lights and Yamaha's Tenori-on, designed by Toshio Iwai, made the grid an instrument. Johan Kotlinski's Little Sound DJ turned the Game Boy into a tracker. Iwai's Electroplankton on the DS inspired Grandad's own SILT. Rez and Guitar Hero made music a game.",
        NULL
    },
    { "2000|Reason|Propellerhead", "2001|Ableton Live|Gerhard Behles, Robert Henke",
      "2000s|Little Sound DJ|Johan Kotlinski", "2004|GarageBand|Apple",
      "2005|Electroplankton|Toshio Iwai", "2006|Monome|Brian Crabtree, Kelli Cain",
      "2007|Tenori-on|Toshio Iwai, Yamaha", "2008|KORG DS-10|KORG, AQ Interactive" }
},
// 12 --------------------------------------------------------------- TOUCH
{
    "TOUCH", "A TABLET", "CONTROLLERS + CODE",
    { 0x3a4450, 0x5cb8e6, 0xff6f5e, 0xfbfbf8 }, 0x5cb8e6,
    {
        "An old tablet, the glass a bit scratched. \"Tap. Type. Let it bloom.\"",
        "Brian Eno and Peter Chilvers' Bloom made the phone into a generative instrument you tap.",
        "Live coders like Sam Aaron and Alex McLean write music as code, in front of an audience.",
        "Tap to bloom notes. Tap a number in the code to change it. Then plug in the cable.",
        NULL
    },
    { "MAKE 6 BLOOMS", "CHANGE A NUMBER IN THE CODE", "PATCH THE CABLE" },
    "LET IT BLOOM",
    {
        "When the App Store opened, Bloom by Brian Eno and Peter Chilvers turned a phone into a slow, glowing instrument. Tablets and grid controllers like Ableton Push made software feel physical again. Teenage Engineering's OP-1 and Korg's Volcas were small, odd and lovable.",
        "Eurorack modular boomed, and Andrew Belt's VCV Rack put modular on every laptop. Sam Aaron's Sonic Pi taught code through music; Alex McLean's TidalCycles and the algorave scene made live coding a party. Sound Shapes turned level design into song writing.",
        NULL
    },
    { "2008|Bloom|Brian Eno, Peter Chilvers", "2011|OP-1|Teenage Engineering",
      "2012|Sonic Pi|Sam Aaron", "2012|Algorave|Alex McLean and others",
      "2013|Push|Ableton", "2013|Volca|Korg", "2017|VCV Rack|Andrew Belt", NULL }
},
// 13 --------------------------------------------------------------- LAB
{
    "THE LAB", "THE SHED KEY", "EVERYTHING, LIVE",
    { 0x1d1a17, 0x7a3e2a, 0xe0a04b, 0xf3e9d2 }, 0xe0a04b,
    {
        "A key on a loop of string. It opens the floor of Grandad's shed.",
        "Down here is his real workshop: a shelf of cartridges, a little crank instrument, notebooks.",
        "And on the bench, one unfinished instrument, waiting.",
        "Turn the crank to spin the rings. Try both pads. Set the drone. Then play it live.",
        NULL
    },
    { "TURN THE CRANK", "TRY BOTH PADS", "SET THE DRONE" },
    "THE LAB",
    {
        "Trackers came back as handhelds like the Polyend Tracker and the Dirtywave M8. Panic's Playdate added a crank. Then AI arrived: tools that split a finished song into its parts, and then tools that write a whole song from a sentence.",
        "Grandad kept building small, strange instruments anyway: ETCH for every console on his shelf, SILT, Orerry, Kaleidoscope. Instruments you have to touch, that sound different every time you play them.",
        NULL
    },
    { "2019|Spleeter stem separation|Deezer", "2020|Polyend Tracker|Polyend", "2021|M8|Dirtywave",
      "2022|Playdate|Panic", "2023|Suno|Suno", "2024|Udio|Udio", "NOW|Synth Centric|Dan Schwebel", NULL }
},
};
