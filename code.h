#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <random>
#include <algorithm>
#include <cctype>

// -------------------------------
// A07: Your original enums/structs
// Copy these *exactly* from A07.
// -------------------------------

// Example shape (leave as-is if you already have them)
enum class PlayerPosition {
    QB, RB, WR, TE,
    // add more if you had them in A07
    NUM_POSITIONS
};

struct Player {
    std::string name = "missing";
    PlayerPosition position = PlayerPosition::NUM_POSITIONS;
    int number = 0;
    int rating = 0;

    // Optional stats fields if you had in A07
    int pass_att = 0;
    int pass_cmp = 0;
    int rush_att = 0;
    int tds = 0;
    int pass_yds = 0;
    int rush_yds = 0;
};

struct Team {
    std::string name = "missing";
    std::vector<Player> roster;
};

struct Scoreboard {
    int homeScore = 0;
    int awayScore = 0;
};

// -------------------------------
// A07: Your function prototypes (pointer-based now)
// Keep the exact function names/signatures you used in A07
// -------------------------------
// Example (adapt these to match your A07 code!)
// void runSinglePossession(Team* home, Team* away, Scoreboard* sb);

// -------------------------------
// A08: New items
// -------------------------------

enum class Error {
    SUCCESS,
    INVALID,
    MISSING,
    UNAVAILABLE,
    NUM_ERRORS
};

// A08 function prototypes
void loadTeam(Team* team, std::ifstream& fin);
std::string chooseOpponent(const std::string& currentTeam,
                           const std::vector<std::string>& teams,
                           int seed);
void saveGameStats(const Team* home, const Team* away);
Error playGame(std::vector<std::string>& teamNames);
void help();
Error displayPlayers(const std::string& teamName);
Error addPlayer(const std::string& teamName,
                const std::string& playerName,
                const std::string& posString,
                int jersey,
                int rating);
Error processRosterCommands();

// Small helpers
bool teamFileExists(const std::string& teamName);
std::string teamFilePath(const std::string& teamName);
bool iequals(const std::string& a, const std::string& b);
bool isValidPosition(const std::string& s);
PlayerPosition toPosition(const std::string& s);
std::string trim(std::string s);
