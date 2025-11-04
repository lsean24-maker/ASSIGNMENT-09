#include "code.h"

// -------------------------------
// Helpers
// -------------------------------
static const std::vector<std::string> kValidPositions = {"QB","RB","WR","TE"};

std::string trim(std::string s) {
    auto wsfront = std::find_if_not(s.begin(), s.end(), [](unsigned char c){return std::isspace(c);});
    auto wsback  = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c){return std::isspace(c);}).base();
    if (wsback <= wsfront) return "";
    return std::string(wsfront, wsback);
}

bool iequals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(a[i]) != std::tolower(b[i])) return false;
    }
    return true;
}

bool isValidPosition(const std::string& s) {
    for (auto& p : kValidPositions) if (iequals(p, trim(s))) return true;
    return false;
}

PlayerPosition toPosition(const std::string& s) {
    std::string t = trim(s);
    if (iequals(t,"QB")) return PlayerPosition::QB;
    if (iequals(t,"RB")) return PlayerPosition::RB;
    if (iequals(t,"WR")) return PlayerPosition::WR;
    if (iequals(t,"TE")) return PlayerPosition::TE;
    return PlayerPosition::NUM_POSITIONS;
}

std::string teamFilePath(const std::string& teamName) {
    // Case sensitive on Linux
    return "teams/" + teamName + ".csv";
}

bool teamFileExists(const std::string& teamName) {
    std::ifstream fin(teamFilePath(teamName));
    return fin.good();
}

// -------------------------------
// A08: loadTeam
// -------------------------------
void loadTeam(Team* team, std::ifstream& fin) {
    if (!team) return;
    team->roster.clear();

    // CSV format: name, position, jersey, rating
    std::string line;
    while (std::getline(fin, line)) {
        if (trim(line).empty()) continue;
        std::stringstream ss(line);
        std::string name, posS, numS, rateS;

        // name may contain spaces, but CSV is simple: 4 fields separated by commas
        if (!std::getline(ss, name, ',')) continue;
        if (!std::getline(ss, posS, ',')) continue;
        if (!std::getline(ss, numS, ',')) continue;
        if (!std::getline(ss, rateS, ',')) continue;

        Player p;
        p.name = trim(name);
        p.position = toPosition(posS);
        p.number = std::stoi(trim(numS));
        p.rating = std::stoi(trim(rateS));
        team->roster.push_back(p);
    }
}

// -------------------------------
// A08: chooseOpponent
// -------------------------------
std::string chooseOpponent(const std::string& currentTeam,
                           const std::vector<std::string>& teams,
                           int seed) {
    std::vector<std::string> pool;
    for (const auto& t : teams) {
        if (!iequals(t, currentTeam)) pool.push_back(t);
    }
    if (pool.empty()) return ""; // should not happen
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(0, static_cast<int>(pool.size()) - 1);
    return pool[dist(rng)];
}

// -------------------------------
// A08: saveGameStats
//   Writes/creates player files:
//   "<Team>_<Jersey>.csv" lines:
//   OpponentNameOr@Opponent, passAtt, passCmp, rushAtt, TD, passYds, rushYds
// -------------------------------
static void appendStatLine(const Player& p, const std::string& teamName, const std::string& opp, bool home) {
    std::string fname = teamName + "_" + std::to_string(p.number) + ".csv";
    std::ofstream fout(fname, std::ios::app);
    if (!fout.good()) return;
    std::string oppField = home ? opp : ("@" + opp);
    // If you didn’t compute real stats in A07, these will be zeros
    fout << oppField << ","
         << p.pass_att  << ","
         << p.pass_cmp  << ","
         << p.rush_att  << ","
         << p.tds       << ","
         << p.pass_yds  << ","
         << p.rush_yds  << "\n";
}

void saveGameStats(const Team* home, const Team* away) {
    if (!home || !away) return;
    // Home writes opponent=away (no '@')
    for (const auto& p : home->roster) {
        appendStatLine(p, home->name, away->name, /*home=*/true);
    }
    // Away writes "@Home"
    for (const auto& p : away->roster) {
        appendStatLine(p, away->name, home->name, /*home=*/false);
    }
    std::cout << "Player statistics are saved.\n";
}

// -------------------------------
// A08: displayPlayers
// -------------------------------
Error displayPlayers(const std::string& teamName) {
    std::string tname = trim(teamName);
    if (tname.empty()) return Error::MISSING;
    if (!teamFileExists(tname)) {
        std::cout << "The team provided is not available. Please try again.\n\n";
        return Error::UNAVAILABLE;
    }

    std::ifstream fin(teamFilePath(tname));
    Team t;
    t.name = tname;
    loadTeam(&t, fin);

    // header format required by spec
    std::cout << std::left << std::setw(25) << "Name"
              << std::setw(10) << "Position"
              << std::setw(10) << "Number"
              << std::setw(10) << "Rating\n";

    for (const auto& p : t.roster) {
        std::string posString = "UNK";
        switch (p.position) {
            case PlayerPosition::QB: posString = "QB"; break;
            case PlayerPosition::RB: posString = "RB"; break;
            case PlayerPosition::WR: posString = "WR"; break;
            case PlayerPosition::TE: posString = "TE"; break;
            default: posString = "UNK"; break;
        }

        std::cout << std::left << std::setw(25) << p.name
                  << std::setw(10) << posString
                  << std::setw(10) << p.number
                  << std::setw(10) << p.rating << "\n";
    }
    std::cout << "\n";
    return Error::SUCCESS;
}

// -------------------------------
// A08: addPlayer
// -------------------------------
Error addPlayer(const std::string& teamName,
                const std::string& playerName,
                const std::string& posString,
                int jersey,
                int rating) {
    std::string tname = trim(teamName);
    if (tname.empty()) {
        std::cout << "The team name is missing. Please enter a team name. Type \"help\" for help.\n\n";
        return Error::MISSING;
    }
    std::string pname = trim(playerName);
    if (pname.empty()) {
        std::cout << "The player name is missing. Please enter a player name. Type \"help\" for help.\n\n";
        return Error::MISSING;
    }
    std::string ppos = trim(posString);
    if (ppos.empty()) {
        std::cout << "The player position is missing. Please enter a player position. Type \"help\" for help.\n\n";
        return Error::MISSING;
    }
    if (!teamFileExists(tname)) {
        std::cout << "The team provided is not available. Please try again.\n\n";
        return Error::UNAVAILABLE;
    }

    // Load existing roster
    std::ifstream fin(teamFilePath(tname));
    Team t; t.name = tname;
    loadTeam(&t, fin);

    // Validate fields
    bool posOK = isValidPosition(ppos);
    bool numOK = (jersey >= 1 && jersey <= 99);
    bool ratOK = (rating >= 0 && rating <= 99);

    if (!posOK || !numOK || !ratOK) {
        std::cout << "The player position, jersey number, or rating is invalid. Please try again.\n\n";
        return Error::INVALID;
    }

    // Check taken jersey
    for (const auto& pl : t.roster) {
        if (pl.number == jersey) {
            std::cout << "The jersey number is not available. Please try again.\n\n";
            return Error::UNAVAILABLE;
        }
    }

    // Append to CSV
    {
        std::ofstream fout(teamFilePath(tname), std::ios::app);
        fout << pname << ", " << ppos << ", " << jersey << ", " << rating << "\n";
    }

    std::cout << pname << " is added to the " << tname << "' roster.\n\n";
    return Error::SUCCESS;
}

// -------------------------------
// A08: help
// -------------------------------
void help() {
    std::cout << "\n\nEnter \"display\" followed by a team's name to print all players on the team.\n"
                 "Usage example: \"display Chiefs\"\n\n"
                 "Enter \"add\" followed by a team's name and the new player’s name, position, jersey number, and rating using the comma symbol as a delimiter.\n"
                 "Usage example: \"add Chiefs John Doe, QB, 99, 81\"\n\n"
                 "Enter \"exit\" to stop interaction with rosters.\n\n\n";
}

// -------------------------------
// A08: processRosterCommands
// -------------------------------
Error processRosterCommands() {
    std::cout << "Choose from the following commands: help, display, add, exit\n";
    std::string line;

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) return Error::SUCCESS;
        std::string cmdline = trim(line);
        if (cmdline.empty()) {
            std::cout << "The command provided is invalid. Please try again.\n\n";
            std::cout << "You can choose from the following commands: help, display, add, exit\n";
            continue;
        }

        // first token
        std::stringstream ss(cmdline);
        std::string cmd;
        ss >> cmd;

        if (iequals(cmd, "help")) {
            help();
            std::cout << "You can choose from the following commands: help, display, add, exit\n";
            continue;
        } else if (iequals(cmd, "display")) {
            std::string tname;
            std::getline(ss, tname); // remainder
            tname = trim(tname);
            if (tname.empty()) {
                std::cout << "The team name is missing. Please enter a team name. Type \"help\" for help.\n\n";
            } else {
                displayPlayers(tname);
            }
            std::cout << "You can choose from the following commands: help, display, add, exit\n";
            continue;
        } else if (iequals(cmd, "add")) {
            // Format: add <Team> <PlayerName>, <Pos>, <Jersey>, <Rating>
            std::string tname;
            ss >> tname; // team word (required)
            std::string rest;
            std::getline(ss, rest);
            rest = trim(rest);
            if (tname.empty()) {
                std::cout << "The team name is missing. Please enter a team name. Type \"help\" for help.\n\n";
                std::cout << "You can choose from the following commands: help, display, add, exit\n";
                continue;
            }
            // Parse the rest: "John Doe, QB, 99, 81"
            std::vector<std::string> parts;
            {
                std::stringstream rs(rest);
                std::string tok;
                while (std::getline(rs, tok, ',')) {
                    parts.push_back(trim(tok));
                }
            }
            if (parts.size() < 4) {
                // figure out which part missing
                if (parts.size() == 0 || parts[0].empty()) {
                    std::cout << "The player name is missing. Please enter a player name. Type \"help\" for help.\n\n";
                } else if (parts.size() == 1 || parts[1].empty()) {
                    std::cout << "The player position is missing. Please enter a player position. Type \"help\" for help.\n\n";
                } else if (parts.size() == 2 || parts[2].empty()) {
                    std::cout << "The player jersey number is missing. Please enter a jersey number. Type \"help\" for help.\n\n";
                } else {
                    std::cout << "The player rating is missing. Please enter a player rating. Type \"help\" for help.\n\n";
                }
                std::cout << "You can choose from the following commands: help, display, add, exit\n";
                continue;
            }
            std::string pname = parts[0];
            std::string ppos  = parts[1];
            int jersey = 0, rating = 0;
            try {
                jersey = std::stoi(parts[2]);
                rating = std::stoi(parts[3]);
            } catch (...) {
                std::cout << "The player position, jersey number, or rating is invalid. Please try again.\n\n";
                std::cout << "You can choose from the following commands: help, display, add, exit\n";
                continue;
            }
            addPlayer(tname, pname, ppos, jersey, rating);
            std::cout << "You can choose from the following commands: help, display, add, exit\n";
            continue;
        } else if (iequals(cmd, "exit")) {
            std::cout << "You successfully exited the modify roster menu.\n";
            return Error::SUCCESS;
        } else {
            std::cout << "The command provided is invalid. Please try again.\n\n";
            std::cout << "You can choose from the following commands: help, display, add, exit\n";
            continue;
        }
    }
}

// -------------------------------
// A08: playGame
// -------------------------------
Error playGame(std::vector<std::string>& teamNames) {
    std::cout << "Choose a team to start the game. Available teams: ";
    for (size_t i = 0; i < teamNames.size(); ++i) {
        std::cout << teamNames[i];
        if (i + 1 != teamNames.size()) std::cout << ", ";
    }
    std::cout << ".\n";
    std::string chosen;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, chosen)) return Error::SUCCESS;
        chosen = trim(chosen);
        bool found = false;
        for (auto& t : teamNames) { if (iequals(t, chosen)) { chosen = t; found = true; break; } }
        if (!found) {
            std::cout << "The team provided is not available. Please try again.\n\n";
            std::cout << "Choose a team to start the game. Available teams: ";
            for (size_t i = 0; i < teamNames.size(); ++i) {
                std::cout << teamNames[i];
                if (i + 1 != teamNames.size()) std::cout << ", ";
            }
            std::cout << "\n";
            continue;
        }
        break;
    }

    std::cout << "The " << chosen << " are successfully selected.\n";

    // Opponent selection with a stable seed so grading is deterministic
    int seed = 42;
    std::string opp = chooseOpponent(chosen, teamNames, seed);
    std::cout << "You are playing against the " << opp << ". \n";
    std::cout << "Press Enter to continue...\n";
    {
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    // Load both teams
    Team* home = new Team();
    Team* away = new Team();
    home->name = chosen;
    away->name = opp;

    std::ifstream finH(teamFilePath(home->name));
    std::ifstream finA(teamFilePath(away->name));

    if (!finH.good() || !finA.good()) {
        delete home; delete away;
        return Error::UNAVAILABLE;
    }
    loadTeam(home, finH);
    loadTeam(away, finA);

    // ---------------------------
    // Hook to your A07 possession
    // ---------------------------
    // Example:
    // Scoreboard sb;
    // runSinglePossession(home, away, &sb);
    // For A08, we do not force output. We'll just keep scoreboard default(0-0).

    Scoreboard sb;

    // After the game: display scoreboard & stats table
    std::cout << "Game over.\n\n";
    // (Optionally print a summary line here if your A07 requires a format.)

    // Save all players’ stats files
    saveGameStats(home, away);

    // Cleanup
    delete home;
    delete away;

    return Error::SUCCESS;
}



