#pragma once
#include <SDL.h>

#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "library.hpp"

// Box covers for the home screen. They live in the Box Covers and Manuals folder (next to the Games
// folder, one folder per console), named like the game file:
// "Box Covers and Manuals/NES/Super Mario Bros. (World).png".
// A picture already there is used as it is, so players can add or replace covers with their own
// (.png or .jpg). Missing ones are downloaded in the background and saved there, from the libretro
// thumbnail library (thumbnails.libretro.com, or its copy on GitHub when that server doesn't have
// it): the USA release's cover, found by matching the game's name against the library's list of
// names. Games with no USA cover there get none.
// Pictures are read on a few threads at once (downloads on one more), and stay loaded when the
// console or the cover size changes (up to a memory limit), so going back is instant.
class Covers {
public:
    ~Covers();
    // cacheDir: Nintendall's own files (name lists, notes of covers that don't exist).
    void start(const std::filesystem::path& cacheDir);
    // The Box Covers and Manuals folder of the console being shown.
    void setFolder(const std::filesystem::path& dir) { folder_ = dir; }
    // The space a cover is shown in (pixels): covers are made exactly that size (stretched a little
    // if their shape is different), so they're sharp and all the same size.
    // A new size (cover size changed with Ctrl + / -, or the screen scale) reloads them.
    void setDisplaySize(int width, int height);
    // A game's cover, or nullptr while it's still loading or if none was found. While a new size
    // loads, the cover at the old size (stretched).
    SDL_Texture* get(const LibraryGame& game);
    // Starts loading a cover that will soon be on screen (just above or below it), after the
    // covers on screen.
    void prefetch(const LibraryGame& game);
    // Makes textures from finished downloads. Call once per frame, before drawing.
    void update(SDL_Renderer* renderer);
    // Picks up covers added, replaced or deleted in the Box Covers and Manuals folder (call every few seconds).
    void recheck(const std::vector<LibraryGame>& games);
    // Loads a game's cover again (a custom cover was just added).
    void reload(const LibraryGame& game);
    // Another console is shown: drops the covers still waiting to load (the loaded ones stay).
    void switchConsole();
    // Frees every texture and drops waiting requests (closing).
    void clear();

private:
    struct Shared;
    struct Entry {
        SDL_Texture* tex = nullptr;
        bool loading = true;  // asked for, not back yet
        bool stale = false;   // tex is at an older size: load it again
        Uint32 lastUsed = 0;  // last drawn (SDL ticks): the oldest go first when memory runs short
        size_t bytes = 0;
        std::string file;  // the picture shown ("" = none), and its time, to notice changes
        std::filesystem::file_time_type time{};
        Uint32 retryAt = 0;  // couldn't be looked up (offline, server trouble): look again then (SDL ticks)
    };
    std::shared_ptr<Shared> shared_;
    std::filesystem::path folder_;
    std::unordered_map<std::string, Entry> textures_;  // by game path
    size_t bytes_ = 0;  // of every texture
    void request(const LibraryGame& game, bool soon);
    void restart();  // drops waiting requests and the pictures being read
    void trim();     // frees the covers drawn longest ago while over the memory limit
};

// The cover picture in `dir` for a game file name (.png, .jpg or .jpeg), or "" if there's none.
std::filesystem::path findCoverFile(const std::filesystem::path& dir, const std::string& fileName);

// Add Custom Cover: makes `picture` (a file the player picked) a game's cover, saved in `dir` (the
// console's Box Covers and Manuals folder) named like the game file. PNG and JPEG pictures are copied as they
// are, BMP and GIF ones saved as PNG. The game's cover already there is replaced (the player chose
// to). Returns "" if it worked, else what went wrong (to show the player).
std::string addCustomCover(const std::filesystem::path& dir, const std::string& fileName,
                           const std::filesystem::path& picture);

// Reads a PNG or JPEG picture into RGBA pixels (4 bytes each), made no bigger than maxW x maxH
// (shrunk, keeping its shape). False if it isn't a picture.
bool decodePicture(const std::vector<uint8_t>& bytes, int maxW, int maxH, std::vector<uint8_t>& rgba, int& w, int& h);

// The web address of a game's box cover (where Nintendall downloads it from), found with the lists
// of names already saved in cacheDir, without going online. "" if there's none. (Discord status.)
std::string coverUrl(const std::filesystem::path& cacheDir, System system, const std::string& fileName,
                     const std::string& title);
