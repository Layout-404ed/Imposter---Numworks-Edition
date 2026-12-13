#ifndef IMPOSTER_GAME_DATA_H
#define IMPOSTER_GAME_DATA_H

#include <stddef.h>

// ============================================================================
// IMPOSTER - DATA-DRIVEN WORD LISTS & HINTS
// ============================================================================
// How to customize content and recompile:
//
// 1. ADDING A WORD TO AN EXISTING CATEGORY:
//    Add a new line inside any kWords_* array using the format:
//      {"Secret Word", "Subtle hint for the imposter"},
//    Keep words short (ideally <= 24 chars) and hints concise (<= 44 chars)
//    so they fit cleanly on the 320x240 NumWorks screen.
//
// 2. ADDING A NEW CATEGORY:
//    a) Define a new `static constexpr WordEntry kWords_MyTopic[] = { ... };`
//    b) Register it inside `kCategories[]` at the bottom of this file using:
//         IMPOSTER_CATEGORY("My Topic", kWords_MyTopic),
//
// 3. REBUILD & UPLOAD:
//    Run `make` (or `make run` with calculator plugged in via USB).
// ============================================================================

namespace GameData {

struct WordEntry {
  const char* word;
  const char* hint;
};

struct Category {
  const char* name;
  const WordEntry* words;
  size_t count;
};

#define IMPOSTER_ARRAY_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))
#define IMPOSTER_CATEGORY(display_name, words_array) \
  { display_name, words_array, IMPOSTER_ARRAY_LEN(words_array) }

// ----------------------------------------------------------------------------
// 1. Food & Drink
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Food[] = {
  {"Pizza",          "Sliced and shared in a box"},
  {"Sushi",          "Rolled bite-sized Japanese dish"},
  {"Taco",           "Folded shell with savory fillings"},
  {"Pancakes",       "Stacked breakfast with syrup"},
  {"Espresso",       "Strong, tiny cup of caffeine"},
  {"Guacamole",      "Mashed green dip for chips"},
  {"Croissant",      "Flaky, buttery French pastry"},
  {"Ramen",          "Steaming bowl of broth and noodles"},
  {"Cheeseburger",   "Grilled patty inside a bun"},
  {"Ice Cream",      "Frozen sweet scoop in a cone"},
  {"Popcorn",        "Crunchy movie-night snack"},
  {"Lasagna",        "Baked layers of pasta and cheese"},
  {"Smoothie",       "Blended cold fruit drink"},
  {"Waffle",         "Grid-patterned toasted breakfast"},
  {"Pretzel",        "Twisted salty baked dough"},
  {"Lemonade",       "Tart summer citrus drink"},
  {"Donut",          "Fried sweet ring with glaze"},
  {"Burrito",        "Tightly wrapped tortilla meal"},
};

// ----------------------------------------------------------------------------
// 2. Animals
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Animals[] = {
  {"Penguin",        "Tuxedo bird that cannot fly"},
  {"Chameleon",      "Reptile that blends into scenery"},
  {"Octopus",        "Clever ocean creature with arms"},
  {"Kangaroo",       "Bouncing marsupial with a pouch"},
  {"Dolphin",        "Playful ocean mammal using clicks"},
  {"Flamingo",       "Tall pink bird balancing on one leg"},
  {"Elephant",       "Massive mammal with a long trunk"},
  {"Sloth",          "Tree-hanging animal in slow motion"},
  {"Cheetah",        "Spotted sprinter of the savanna"},
  {"Owl",            "Nocturnal bird with rotating head"},
  {"Peacock",        "Bird with a flashy feathered fan"},
  {"Hedgehog",       "Small spiky mammal that curls up"},
  {"Shark",          "Apex ocean predator with fins"},
  {"Giraffe",        "Tallest browser of treetop leaves"},
  {"Panda",          "Black-and-white bamboo eater"},
  {"Bat",            "Flying mammal that hunts at night"},
  {"Koala",          "Eucalyptus-munching tree sleeper"},
  {"Crocodile",      "Armored river ambush reptile"},
};

// ----------------------------------------------------------------------------
// 3. Places & Landmarks
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Places[] = {
  {"Eiffel Tower",   "Iron Parisian icon"},
  {"Airport",        "Gates, luggage, and boarding passes"},
  {"Library",        "Quiet building full of shelves"},
  {"Submarine",      "Vessel cruising beneath the waves"},
  {"Beach",          "Sand, surf, and umbrellas"},
  {"Hospital",       "White coats and emergency rooms"},
  {"Museum",         "Glass cases of art and history"},
  {"Theme Park",     "Roller coasters and cotton candy"},
  {"Space Station",  "Orbiting lab in zero gravity"},
  {"Volcano",        "Mountain hiding molten rock"},
  {"Subway",         "Underground commuter rail"},
  {"Pyramid",        "Ancient triangular desert tomb"},
  {"Lighthouse",     "Coastal tower guiding ships"},
  {"Gym",            "Weights, treadmills, and sweat"},
  {"Movie Theater",  "Dark room with a giant screen"},
  {"Campsite",       "Tents, sleeping bags, and a fire"},
  {"Bakery",         "Early morning smell of warm bread"},
  {"Aquarium",       "Glass tunnels surrounded by fish"},
};

// ----------------------------------------------------------------------------
// 4. Movies & TV
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Entertainment[] = {
  {"Star Wars",      "Lightsabers in a distant galaxy"},
  {"Harry Potter",   "Wands, owls, and magic school"},
  {"Jurassic Park",  "Island theme park gone prehistoric"},
  {"Spider-Man",     "Wall-crawling New York hero"},
  {"The Matrix",     "Red pill, blue pill simulation"},
  {"Titanic",        "Doomed luxury ocean liner"},
  {"Minecraft",      "Blocky world of mining and crafting"},
  {"Stranger Things","Upside-down small-town mystery"},
  {"Toy Story",      "Playroom friends who come alive"},
  {"Batman",         "Caped billionaire vigilante"},
  {"Finding Nemo",   "Ocean search for a lost clownfish"},
  {"The Office",     "Awkward paper company comedy"},
  {"Avatar",         "Blue alien world of Pandora"},
  {"Shrek",          "Grumpy green swamp ogre"},
  {"Inception",      "Heist inside layered dreams"},
  {"Mario Kart",     "Rainbow tracks and banana peels"},
  {"Pokemon",        "Pocket monsters caught in balls"},
  {"Frozen",         "Ice queen and a talking snowman"},
};

// ----------------------------------------------------------------------------
// 5. Sports & Games
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Sports[] = {
  {"Basketball",     "Hoops, dribbles, and three-pointers"},
  {"Chess",          "64 squares and a trapped king"},
  {"Soccer",         "90 minutes and a goalkeeper"},
  {"Tennis",         "Rackets, nets, and love-all"},
  {"Bowling",        "Heavy ball aimed at ten pins"},
  {"Surfing",        "Balancing on moving ocean swells"},
  {"Monopoly",       "Board game of rent and bankruptcies"},
  {"Swimming",       "Laps, goggles, and flip turns"},
  {"Baseball",       "Bats, bases, and nine innings"},
  {"Archery",        "Bowstring aimed at a bullseye"},
  {"Skateboarding",  "Four wheels, tricks, and ramps"},
  {"Poker",          "Bluffing with a five-card hand"},
  {"Volleyball",     "Bumps, sets, and spikes over a net"},
  {"Golf",           "Clubs, greens, and lowest score"},
  {"Hide and Seek",  "Countdown followed by quiet hiding"},
  {"Boxing",         "Gloves, rounds, and a squared ring"},
  {"Uno",            "Draw-four cards and color matches"},
  {"Snowboarding",   "Carving down a wintry mountain"},
};

// ----------------------------------------------------------------------------
// 6. Everyday Objects
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Objects[] = {
  {"Calculator",     "Pocket math cruncher with keys"},
  {"Umbrella",       "Folds out when storm clouds gather"},
  {"Headphones",     "Private audio worn over the ears"},
  {"Backpack",       "Strapped carrier for daily gear"},
  {"Toothbrush",     "Bristles used twice every day"},
  {"Mirror",         "Reflective glass on the wall"},
  {"Alarm Clock",    "Loud morning wake-up enemy"},
  {"Flashlight",     "Handheld beam in the dark"},
  {"Sunglasses",     "Tinted lenses for bright days"},
  {"Pillow",         "Soft headrest for sleeping"},
  {"Keychain",       "Jangling metal ring in a pocket"},
  {"Microwave",      "Fast kitchen box that beeps"},
  {"Scissors",       "Two pivoted blades for cutting"},
  {"Compass",        "Magnetized needle pointing north"},
  {"Notebook",       "Bound pages for writing ideas"},
  {"Water Bottle",   "Refillable hydration companion"},
  {"Watch",          "Timepiece strapped to a wrist"},
  {"Bicycle",        "Two-wheeled pedal transport"},
};

// ----------------------------------------------------------------------------
// 7. Professions
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Professions[] = {
  {"Astronaut",      "Trained for life in a spacesuit"},
  {"Chef",           "Commands the kitchen and knives"},
  {"Detective",      "Follows clues to solve mysteries"},
  {"Pilot",          "Captains a cockpit above clouds"},
  {"Firefighter",    "Rushes toward smoke and sirens"},
  {"Doctor",         "Stethoscope and patient diagnoses"},
  {"Teacher",        "Guides a classroom every weekday"},
  {"Magician",       "Sleight of hand and illusions"},
  {"Architect",      "Blueprints for buildings and skylines"},
  {"Photographer",   "Captures moments through a lens"},
  {"Mechanic",       "Wrenches, engines, and grease"},
  {"Dentist",        "Checks cavities and bright smiles"},
  {"DJ",             "Mixes beats behind turntables"},
  {"Lawyer",         "Argues cases in a courtroom"},
  {"Veterinarian",   "Heals pets and animals"},
  {"Journalist",     "Chases headlines and interviews"},
  {"Lifeguard",      "Watches the water from a high chair"},
  {"Barista",        "Steams milk and pours latte art"},
};

// ----------------------------------------------------------------------------
// 8. Tech & Science
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Tech[] = {
  {"Black Hole",     "Gravity so strong light escapes not"},
  {"Wi-Fi",          "Invisible signal connecting devices"},
  {"DNA",            "Twisted ladder of genetic code"},
  {"Robot",          "Programmable mechanical helper"},
  {"Telescope",      "Lens aimed at distant stars"},
  {"Battery",        "Stores portable electrical charge"},
  {"Satellite",      "Machine circling Earth from above"},
  {"Microscope",     "Reveals tiny invisible cells"},
  {"Laser",          "Focused narrow beam of light"},
  {"Magnet",         "Invisible pull on iron and steel"},
  {"Keyboard",       "Rows of letters for typing"},
  {"Solar Panel",    "Turns sunlight into electricity"},
  {"Algorithm",      "Step-by-step recipe for a computer"},
  {"Volcanic Ash",   "Fine dust from an eruption"},
  {"Bluetooth",      "Short-range wireless pairing"},
  {"Prism",          "Splits white light into a rainbow"},
  {"Rocket",         "Engines roaring toward orbit"},
  {"3D Printer",     "Builds solid parts layer by layer"},
};

// ============================================================================
// CATEGORY REGISTRY
// Add or reorder categories here. The app reads this table automatically.
// ============================================================================
static constexpr Category kCategories[] = {
  IMPOSTER_CATEGORY("Food & Drink",       kWords_Food),
  IMPOSTER_CATEGORY("Animals",            kWords_Animals),
  IMPOSTER_CATEGORY("Places & Landmarks", kWords_Places),
  IMPOSTER_CATEGORY("Movies & TV",        kWords_Entertainment),
  IMPOSTER_CATEGORY("Sports & Games",     kWords_Sports),
  IMPOSTER_CATEGORY("Everyday Objects",   kWords_Objects),
  IMPOSTER_CATEGORY("Professions",        kWords_Professions),
  IMPOSTER_CATEGORY("Tech & Science",     kWords_Tech),
};

static constexpr size_t kCategoryCount = IMPOSTER_ARRAY_LEN(kCategories);

}  // namespace GameData

#endif  // IMPOSTER_GAME_DATA_H
