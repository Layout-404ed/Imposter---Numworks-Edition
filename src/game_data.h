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
//      {"Secret Word", "Vague hint"},
//    Keep words short (ideally <= 24 chars) and hints intentionally subtle
//    (1-3 words) so the imposter still has to listen closely and bluff.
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
  {"Pizza",          "Friday"},
  {"Sushi",          "Cold"},
  {"Taco",           "Messy"},
  {"Pancakes",       "Sunday"},
  {"Espresso",       "Tiny"},
  {"Guacamole",      "Extra"},
  {"Croissant",      "Morning"},
  {"Ramen",          "Late night"},
  {"Cheeseburger",   "Classic"},
  {"Ice Cream",      "Summer"},
  {"Popcorn",        "Loud"},
  {"Lasagna",        "Heavy"},
  {"Smoothie",       "Thick"},
  {"Waffle",         "Crisp"},
  {"Pretzel",        "Twisted"},
  {"Lemonade",       "Stand"},
  {"Donut",          "Office"},
  {"Burrito",        "Foil"},
};

// ----------------------------------------------------------------------------
// 2. Animals
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Animals[] = {
  {"Penguin",        "Formal"},
  {"Chameleon",      "Shy"},
  {"Octopus",        "Smart"},
  {"Kangaroo",       "South"},
  {"Dolphin",        "Social"},
  {"Flamingo",       "Balance"},
  {"Elephant",       "Memory"},
  {"Sloth",          "Patient"},
  {"Cheetah",        "Rush"},
  {"Owl",            "Quiet"},
  {"Peacock",        "Showoff"},
  {"Hedgehog",       "Defensive"},
  {"Shark",          "Ancient"},
  {"Giraffe",        "Reach"},
  {"Panda",          "Rare"},
  {"Bat",            "Echo"},
  {"Koala",          "Sleepy"},
  {"Crocodile",      "Still"},
};

// ----------------------------------------------------------------------------
// 3. Places & Landmarks
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Places[] = {
  {"Eiffel Tower",   "Postcard"},
  {"Airport",        "Waiting"},
  {"Library",        "Whisper"},
  {"Submarine",      "Cramped"},
  {"Beach",          "Towel"},
  {"Hospital",       "Bright"},
  {"Museum",         "Old"},
  {"Theme Park",     "Lines"},
  {"Space Station",  "Quiet"},
  {"Volcano",        "Pressure"},
  {"Subway",         "Rush"},
  {"Pyramid",        "Dry"},
  {"Lighthouse",     "Lonely"},
  {"Gym",            "Routine"},
  {"Movie Theater",  "Sticky"},
  {"Campsite",       "Smoke"},
  {"Bakery",         "Early"},
  {"Aquarium",       "Blue"},
};

// ----------------------------------------------------------------------------
// 4. Movies & TV
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Entertainment[] = {
  {"Star Wars",      "Legacy"},
  {"Harry Potter",   "British"},
  {"Jurassic Park",  "Island"},
  {"Spider-Man",     "Teen"},
  {"The Matrix",     "Green"},
  {"Titanic",        "Cold"},
  {"Minecraft",      "Endless"},
  {"Stranger Things","Eighties"},
  {"Toy Story",      "Childhood"},
  {"Batman",         "Dark"},
  {"Finding Nemo",   "Lost"},
  {"The Office",     "Awkward"},
  {"Avatar",         "Tall"},
  {"Shrek",          "Layers"},
  {"Inception",      "Spinning"},
  {"Mario Kart",     "Chaos"},
  {"Pokemon",        "Collect"},
  {"Frozen",         "Sister"},
};

// ----------------------------------------------------------------------------
// 5. Sports & Games
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Sports[] = {
  {"Basketball",     "Squeak"},
  {"Chess",          "Silent"},
  {"Soccer",         "Global"},
  {"Tennis",         "Back and forth"},
  {"Bowling",        "Shoes"},
  {"Surfing",        "Wait"},
  {"Monopoly",       "Arguments"},
  {"Swimming",       "Breath"},
  {"Baseball",       "Slow"},
  {"Archery",        "Focus"},
  {"Skateboarding",  "Concrete"},
  {"Poker",          "Faces"},
  {"Volleyball",     "Sand"},
  {"Golf",           "Polite"},
  {"Hide and Seek",  "Count"},
  {"Boxing",         "Bell"},
  {"Uno",            "Betrayal"},
  {"Snowboarding",   "Lift"},
};

// ----------------------------------------------------------------------------
// 6. Everyday Objects
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Objects[] = {
  {"Calculator",     "Exam"},
  {"Umbrella",       "Forgotten"},
  {"Headphones",     "Escape"},
  {"Backpack",       "Heavy"},
  {"Toothbrush",     "Routine"},
  {"Mirror",         "Honest"},
  {"Alarm Clock",    "Dread"},
  {"Flashlight",     "Outage"},
  {"Sunglasses",     "Shade"},
  {"Pillow",         "Flip"},
  {"Keychain",       "Noise"},
  {"Microwave",      "Hum"},
  {"Scissors",       "Sharp"},
  {"Compass",        "Lost"},
  {"Notebook",       "Blank"},
  {"Water Bottle",   "Clank"},
  {"Watch",          "Glance"},
  {"Bicycle",        "Chain"},
};

// ----------------------------------------------------------------------------
// 7. Professions
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Professions[] = {
  {"Astronaut",      "Remote"},
  {"Chef",           "Heat"},
  {"Detective",      "Hunch"},
  {"Pilot",          "Checklist"},
  {"Firefighter",    "Shift"},
  {"Doctor",         "Pager"},
  {"Teacher",        "Chalk"},
  {"Magician",       "Distraction"},
  {"Architect",      "Scale"},
  {"Photographer",   "Timing"},
  {"Mechanic",       "Noise"},
  {"Dentist",        "Small talk"},
  {"DJ",             "Transition"},
  {"Lawyer",         "Fine print"},
  {"Veterinarian",   "Gentle"},
  {"Journalist",     "Deadline"},
  {"Lifeguard",      "Whistle"},
  {"Barista",        "Names"},
};

// ----------------------------------------------------------------------------
// 8. Tech & Science
// ----------------------------------------------------------------------------
static constexpr WordEntry kWords_Tech[] = {
  {"Black Hole",     "Final"},
  {"Wi-Fi",          "Bars"},
  {"DNA",            "Code"},
  {"Robot",          "Repeat"},
  {"Telescope",      "Patience"},
  {"Battery",        "Percent"},
  {"Satellite",      "Drift"},
  {"Microscope",     "Tiny"},
  {"Laser",          "Straight"},
  {"Magnet",         "Pull"},
  {"Keyboard",       "Click"},
  {"Solar Panel",    "Roof"},
  {"Algorithm",      "Feed"},
  {"Volcanic Ash",   "Gray"},
  {"Bluetooth",      "Pair"},
  {"Prism",          "Split"},
  {"Rocket",         "Countdown"},
  {"3D Printer",     "Hours"},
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
