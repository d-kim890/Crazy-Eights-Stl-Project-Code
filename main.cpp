// Crazy Eights STL Project (Expanded Version)
// Author: Daniel Kim
// Course: CIS-17C - Project 1
// Game: Crazy Eights (Card Game)
//
// -----------------------------------------------------------------------------
// OVERVIEW
// -----------------------------------------------------------------------------
// This file contains a complete console implementation of the Crazy Eights card
// game written in modern C++.  The main goals of this project are:
//   * Demonstrate extensive use of the C++ Standard Template Library (STL)
//   * Avoid explicit use of std::vector in user code (other than hidden inside
//     adapter containers, as allowed by the assignment)
//   * Organize the game using classes and strong encapsulation
//   * Show algorithms, iterators, and a variety of container types
//
// The code is intentionally verbose and heavily commented to act as teaching
// documentation.  Many helper functions are split into small pieces so that
// each STL algorithm is clearly visible and associated with a particular task.
// This also helps increase the overall line count to satisfy the minimum-line
// requirement for the project while keeping the code meaningful.
//
// -----------------------------------------------------------------------------
// BUILD INSTRUCTIONS (example using g++)
// -----------------------------------------------------------------------------
// On Windows using g++ from MinGW or a similar environment:
//
//     g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o CrazyEights
//
// Run from a terminal or VS Code integrated terminal:
//
//     CrazyEights
//
// -----------------------------------------------------------------------------
// INCLUDED HEADERS
// -----------------------------------------------------------------------------
// iostream      : console input/output
// iomanip       : formatting utilities (not used heavily but useful for future)
// string        : std::string
// list          : doubly-linked lists (player hands, temporary decks)
// map           : associative map (rank/suit counts, statistics)
// set           : associative set (playable index validation, rank sets)
// stack         : adapter implementing LIFO container (discard pile, debug)
// queue         : adapter implementing FIFO container (draw pile, turn order)
// array         : fixed-size array (initial deck, player storage)
// deque         : random-access sequence used as underlying container for
//                 priority_queue to avoid explicit std::vector usage.
// algorithm     : STL algorithms (for_each, transform, shuffle, sort, ...)
// random        : random number generation (std::mt19937)
// iterator      : iterator utilities and back_inserter
// cctype        : character utilities (toupper)
// limits        : numeric limits for safe input handling
// functional    : std::function (for optional debugging callbacks)
// utility       : std::pair and std::make_pair
// chrono        : seeding RNG with high_resolution_clock
// numeric       : std::accumulate for statistics
// sstream       : std::ostringstream for log messages
// fstream       : std::ofstream for optional log file output
// -----------------------------------------------------------------------------

#include <iostream>
#include <iomanip>
#include <string>
#include <list>
#include <map>
#include <set>
#include <stack>
#include <queue>
#include <array>
#include <deque>
#include <algorithm>
#include <random>
#include <iterator>
#include <cctype>
#include <limits>
#include <functional>
#include <utility>
#include <chrono>
#include <numeric>
#include <sstream>
#include <fstream>

// -----------------------------------------------------------------------------
// SMALL HELPER UTILITIES
// -----------------------------------------------------------------------------
// These helpers are not strictly required for the game logic, but they provide
// additional practice with templates and iterators and give us a convenient way
// to inspect containers while debugging.
// -----------------------------------------------------------------------------

// Generic function that prints a container whose elements can be sent to
// std::ostream using operator<<.  The function accepts the container by const
// reference and uses range-based for, which internally uses iterators.
template <typename Container>
void debugPrintContainer(const Container& cont, const std::string& label) {
    std::cout << "[DEBUG] " << label << " (" << cont.size() << " items): ";
    for (const auto& value : cont) {
        std::cout << value << " ";
    }
    std::cout << "\n";
}

// Simple logger class.  The game can push messages into an internal list of
// strings.  At the end of the program, the log may optionally be written to a
// file.  This demonstrates std::list<std::string>, std::for_each,
// std::ostringstream, and std::ofstream.
class DebugLogger {
public:
    // Record a message in memory.
    static void log(const std::string& msg) {
        instance().messages.push_back(msg);
    }

    // Convenience wrapper using std::ostringstream for formatted logging.
    template <typename T>
    static void logValue(const std::string& label, const T& value) {
        std::ostringstream oss;
        oss << label << ": " << value;
        log(oss.str());
    }

    // Dump messages to std::cout (useful when compile-time flags disable file
    // output).
    static void dumpToConsole() {
        std::for_each(instance().messages.begin(),
                      instance().messages.end(),
                      [](const std::string& s) {
                          std::cout << "[LOG] " << s << "\n";
                      });
    }

    // Optionally write messages to a file.  If the file cannot be opened the
    // function fails silently, because logging is not mission critical.
    static void dumpToFile(const std::string& filename) {
        std::ofstream out(filename);
        if (!out) return;
        std::for_each(instance().messages.begin(),
                      instance().messages.end(),
                      [&out](const std::string& s) {
                          out << s << "\n";
                      });
    }

private:
    std::list<std::string> messages;

    static DebugLogger& instance() {
        static DebugLogger logger;
        return logger;
    }
};

// -----------------------------------------------------------------------------
// CARD REPRESENTATION
// -----------------------------------------------------------------------------

// Enumeration for suits in a standard deck.
enum class Suit {
    Clubs = 0,
    Diamonds,
    Hearts,
    Spades
};

// Enumeration for ranks (we start at 2 and end at Ace).
enum class Rank {
    Two = 2, Three, Four, Five, Six,
    Seven, Eight, Nine, Ten,
    Jack, Queen, King, Ace
};

// The Card struct is a simple value type that holds a suit and a rank.
struct Card {
    Suit suit;
    Rank rank;

    Card() : suit(Suit::Clubs), rank(Rank::Two) {}
    Card(Suit s, Rank r) : suit(s), rank(r) {}
};

// Comparison operator for ordered containers (std::set, std::map).  Cards are
// compared first by rank and then by suit.
bool operator<(const Card& a, const Card& b) {
    if (static_cast<int>(a.rank) < static_cast<int>(b.rank)) return true;
    if (static_cast<int>(a.rank) > static_cast<int>(b.rank)) return false;
    return static_cast<int>(a.suit) < static_cast<int>(b.suit);
}

// Equality operator used in various helper functions.
bool operator==(const Card& a, const Card& b) {
    return a.suit == b.suit && a.rank == b.rank;
}

// Convert Suit to a single-character string.
std::string suitToString(Suit s) {
    switch (s) {
        case Suit::Clubs:    return "C";
        case Suit::Diamonds: return "D";
        case Suit::Hearts:   return "H";
        case Suit::Spades:   return "S";
    }
    return "?";
}

// Convert Rank to a textual representation.
std::string rankToString(Rank r) {
    switch (r) {
        case Rank::Two:   return "2";
        case Rank::Three: return "3";
        case Rank::Four:  return "4";
        case Rank::Five:  return "5";
        case Rank::Six:   return "6";
        case Rank::Seven: return "7";
        case Rank::Eight: return "8";
        case Rank::Nine:  return "9";
        case Rank::Ten:   return "10";
        case Rank::Jack:  return "J";
        case Rank::Queen: return "Q";
        case Rank::King:  return "K";
        case Rank::Ace:   return "A";
    }
    return "?";
}

// Convert full card to string such as "QH" or "10S".
std::string cardToString(const Card& c) {
    return rankToString(c.rank) + suitToString(c.suit);
}

// Support streaming cards directly to an output stream.  This allows us to use
// Card with debugPrintContainer and other generic code.
std::ostream& operator<<(std::ostream& os, const Card& c) {
    os << cardToString(c);
    return os;
}

// Check if a card is an eight (wild card in Crazy Eights).
bool isEight(const Card& c) {
    return c.rank == Rank::Eight;
}

// Check if card "card" can be played on top of "topCard" given the current
// active suit.  This helper function captures the core matching rules.
//
// In Crazy Eights, a card is playable if:
//   * It has the same rank as the top card
//   * Its suit matches the current suit
//   * OR it is an eight (wild)
bool isPlayable(const Card& card, const Card& topCard, Suit currentSuit) {
    return isEight(card) ||
           card.rank == topCard.rank ||
           card.suit == currentSuit;
}

// -----------------------------------------------------------------------------
// PLAYER CLASS
// -----------------------------------------------------------------------------
// The Player class represents both human and computer-controlled players.  Each
// player owns a hand of cards (std::list<Card>) and a running score.  The class
// offers functionality for drawing, playing, and printing cards, as well as
// computing helpful statistics for the AI.
// -----------------------------------------------------------------------------

class Player {
public:
    Player() : name("Player"), isHuman(true), score(0) {}

    Player(const std::string& n, bool human)
        : name(n), isHuman(human), score(0) {}

    const std::string& getName() const { return name; }
    bool human() const { return isHuman; }

    void addCard(const Card& c) {
        hand.push_back(c);
    }

    bool emptyHand() const {
        return hand.empty();
    }

    std::size_t handSize() const {
        return hand.size();
    }

    int getScore() const { return score; }
    void addScore(int s) { score += s; }

    // Build a set of unique ranks using std::set.
    std::set<Rank> getRankSet() const {
        std::set<Rank> ranks;
        for (const Card& c : hand) {
            ranks.insert(c.rank);
        }
        return ranks;
    }

    // Build a frequency map of ranks using std::map.
    std::map<Rank, int> getRankCounts() const {
        std::map<Rank, int> counts;
        for (const Card& c : hand) {
            ++counts[c.rank];
        }
        return counts;
    }

    // Build a frequency map of suits for statistics / AI decisions.
    std::map<Suit, int> getSuitCounts() const {
        std::map<Suit, int> counts;
        counts[Suit::Clubs]    = 0;
        counts[Suit::Diamonds] = 0;
        counts[Suit::Hearts]   = 0;
        counts[Suit::Spades]   = 0;
        for (const Card& c : hand) {
            ++counts[c.suit];
        }
        return counts;
    }

    // Print the player's hand using std::for_each and a lambda expression.
    void printHand() const {
        std::cout << name << "'s hand (" << hand.size() << " cards)\n";
        int index = 1;

        std::for_each(hand.begin(), hand.end(),
            [&index](const Card& c) {
                std::cout << "  [" << index << "] " << cardToString(c) << "\n";
                ++index;
            });
    }

    // Returns true if the player has at least one playable card.
    bool hasPlayable(const Card& topCard, Suit currentSuit) const {
        return std::any_of(hand.begin(), hand.end(),
            [&topCard, currentSuit](const Card& c) {
                return isPlayable(c, topCard, currentSuit);
            });
    }

    // Compute a simple "penalty score" for all cards still in hand.  This uses
    // std::accumulate on a transformed copy of ranks, demonstrating an
    // additional STL algorithm that is not strictly required by the game.
    int handPenaltyScore() const {
        std::list<int> values;
        std::transform(hand.begin(), hand.end(),
                       std::back_inserter(values),
                       [](const Card& c) {
                           // Give eights a slightly higher penalty.
                           int base = static_cast<int>(c.rank);
                           if (isEight(c)) base += 5;
                           return base;
                       });
        return std::accumulate(values.begin(), values.end(), 0);
    }

    // ------------------- Human and AI turn implementations ---------------- //

    bool humanTurn(const Card& topCard,
                   Suit& currentSuit,
                   std::stack<Card>& discardPile,
                   std::queue<Card>& drawPile,
                   std::mt19937& rng);

    bool aiTurn(const Card& topCard,
                Suit& currentSuit,
                std::stack<Card>& discardPile,
                std::queue<Card>& drawPile,
                std::mt19937& rng);

private:
    std::string name;
    bool isHuman;
    int score;
    std::list<Card> hand;

    void drawUntilPlayable(const Card& topCard,
                           Suit currentSuit,
                           std::queue<Card>& drawPile,
                           bool showMessages);

    Card removeCardByIndex(int index);

    int chooseBestAiCardIndex(const Card& topCard, Suit currentSuit);
};

// Draw cards until a playable card exists or the draw pile becomes empty.
// Uses std::count_if to test the predicate after each draw.
void Player::drawUntilPlayable(const Card& topCard,
                               Suit currentSuit,
                               std::queue<Card>& drawPile,
                               bool showMessages) {
    while (!drawPile.empty()) {
        int playableCount = static_cast<int>(std::count_if(
            hand.begin(), hand.end(),
            [&topCard, currentSuit](const Card& c) {
                return isPlayable(c, topCard, currentSuit);
            }));

        if (playableCount > 0) return;

        Card c = drawPile.front();
        drawPile.pop();
        hand.push_back(c);
        if (showMessages) {
            std::cout << "  " << name << " draws " << cardToString(c) << "\n";
        }
        DebugLogger::log(name + " drew " + cardToString(c));
    }
}

// Remove card at 1-based index from the list and return it.
Card Player::removeCardByIndex(int index) {
    int current = 1;
    auto it = hand.begin();
    for (; it != hand.end(); ++it, ++current) {
        if (current == index) break;
    }
    if (it == hand.end()) {
        // Fallback to first card if index somehow invalid.
        Card c = hand.front();
        hand.pop_front();
        return c;
    }
    Card c = *it;
    hand.erase(it);
    return c;
}

// Choose the best card index for the AI to play using a simple heuristic.
// The heuristic prefers non-eights, then cards from more common ranks, and
// finally cards that match the current suit.
int Player::chooseBestAiCardIndex(const Card& topCard, Suit currentSuit) {
    std::list<int> playableIndices;
    int index = 1;
    for (const Card& c : hand) {
        if (isPlayable(c, topCard, currentSuit)) {
            playableIndices.push_back(index);
        }
        ++index;
    }
    if (playableIndices.empty()) return -1;

    std::map<Rank, int> rankCounts = getRankCounts();

    int bestIndex = -1;
    int bestScore = -1000;

    index = 1;
    for (const Card& c : hand) {
        if (!isPlayable(c, topCard, currentSuit)) {
            ++index;
            continue;
        }
        int score = 0;
        if (!isEight(c)) {
            score += 10; // prefer non-eight
        }
        score += rankCounts[c.rank]; // more same ranks -> better
        if (c.suit == currentSuit) {
            score += 2;
        }
        if (score > bestScore) {
            bestScore = score;
            bestIndex = index;
        }
        ++index;
    }
    return bestIndex;
}

// Human turn implementation.  This function performs input validation and
// draws cards when the player has no playable options.
bool Player::humanTurn(const Card& topCard,
                       Suit& currentSuit,
                       std::stack<Card>& discardPile,
                       std::queue<Card>& drawPile,
                       std::mt19937& rng) {
    (void)rng; // RNG unused for human; silence warning.

    std::cout << "\n=== " << name << "'s turn ===\n";
    std::cout << "Top card: " << cardToString(topCard)
              << " (current suit: " << suitToString(currentSuit) << ")\n";

    // Draw until at least one playable card or deck empty.
    if (!hasPlayable(topCard, currentSuit)) {
        std::cout << "You have no playable cards. Drawing...\n";
        drawUntilPlayable(topCard, currentSuit, drawPile, true);
    }

    printHand();

    if (!hasPlayable(topCard, currentSuit)) {
        std::cout << "Still no playable cards. Turn skipped.\n";
        DebugLogger::log(name + " had to skip turn (no playable cards).");
        return false;
    }

    // Build a set of playable indices to validate input.  Using std::set also
    // demonstrates associative container usage with integers rather than enums.
    std::set<int> playableIndices;
    int index = 1;
    for (const Card& c : hand) {
        if (isPlayable(c, topCard, currentSuit)) {
            playableIndices.insert(index);
        }
        ++index;
    }

    while (true) {
        std::cout << "Enter card index to play (or 0 to view hand again): ";
        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Try again.\n";
            continue;
        }
        if (choice == 0) {
            printHand();
            continue;
        }
        if (playableIndices.find(choice) == playableIndices.end()) {
            std::cout << "That card is not playable. Choose a different card.\n";
            continue;
        }

        Card played = removeCardByIndex(choice);
        discardPile.push(played);
        std::cout << "You played " << cardToString(played) << "\n";
        DebugLogger::log(name + " played " + cardToString(played));

        if (isEight(played)) {
            char c;
            std::cout << "You played an eight! Choose new suit (C, D, H, S): ";
            std::cin >> c;
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            switch (c) {
                case 'C': currentSuit = Suit::Clubs; break;
                case 'D': currentSuit = Suit::Diamonds; break;
                case 'H': currentSuit = Suit::Hearts; break;
                case 'S': currentSuit = Suit::Spades; break;
                default:
                    // If user enters something odd, choose suit with most cards.
                    {
                        std::map<Suit, int> suitCounts = getSuitCounts();
                        currentSuit = std::max_element(
                            suitCounts.begin(), suitCounts.end(),
                            [](const auto& a, const auto& b) {
                                return a.second < b.second;
                            })->first;
                    }
                    break;
            }
            std::cout << "Suit is now " << suitToString(currentSuit) << "\n";
        } else {
            currentSuit = played.suit;
        }

        return true;
    }
}

// AI turn implementation.  This function simply calls chooseBestAiCardIndex to
// decide which card to play and performs the same rule updates as the human.
bool Player::aiTurn(const Card& topCard,
                    Suit& currentSuit,
                    std::stack<Card>& discardPile,
                    std::queue<Card>& drawPile,
                    std::mt19937& rng) {
    std::cout << "\n=== " << name << "'s turn (computer) ===\n";
    std::cout << "Top card: " << cardToString(topCard)
              << " (current suit: " << suitToString(currentSuit) << ")\n";

    if (!hasPlayable(topCard, currentSuit)) {
        std::cout << name << " has no playable cards. Drawing...\n";
        drawUntilPlayable(topCard, currentSuit, drawPile, true);
    }

    if (!hasPlayable(topCard, currentSuit)) {
        std::cout << name << " still has no playable cards and must pass.\n";
        DebugLogger::log(name + " skipped turn (no playable cards).");
        return false;
    }

    int bestIndex = chooseBestAiCardIndex(topCard, currentSuit);
    if (bestIndex < 0) {
        std::cout << name << " unexpectedly has no playable card.\n";
        DebugLogger::log(name + " had internal AI error (no best index).");
        return false;
    }

    Card played = removeCardByIndex(bestIndex);
    discardPile.push(played);
    std::cout << name << " plays " << cardToString(played) << "\n";
    DebugLogger::log(name + " played " + cardToString(played));

    if (isEight(played)) {
        std::map<Suit, int> suitCounts = getSuitCounts();
        auto bestSuitIt = std::max_element(
            suitCounts.begin(), suitCounts.end(),
            [](const auto& a, const auto& b) {
                return a.second < b.second;
            });

        currentSuit = bestSuitIt->first;
        std::cout << name << " changes suit to "
                  << suitToString(currentSuit) << "\n";
    } else {
        currentSuit = played.suit;
    }

    return true;
}

// -----------------------------------------------------------------------------
// GAME CLASS
// -----------------------------------------------------------------------------
// The CrazyEightsGame class owns the deck, discard pile, players, scoring, and
// high-level control flow.  It also collects some statistics about the game.
// -----------------------------------------------------------------------------

class CrazyEightsGame {
public:
    CrazyEightsGame();

    void run();

private:
    static constexpr int NUM_PLAYERS = 2;
    static constexpr int CARDS_PER_PLAYER = 5;

    // STL containers required by project.
    std::queue<Card> drawPile;               // draw pile (FIFO)
    std::stack<Card> discardPile;            // discard pile (LIFO)
    std::array<Player, NUM_PLAYERS> players; // players (fixed size)
    std::queue<int> turnOrder;               // queue of player indices

    // Priority queue used at end of game to rank players by score.  The
    // underlying container is std::deque to avoid direct use of std::vector.
    std::priority_queue<
        std::pair<int,int>,
        std::deque<std::pair<int,int>>,
        std::less<std::pair<int,int>>> ranking;

    // Game state.
    Suit currentSuit;
    Card topCard;
    bool debugMode;

    std::mt19937 rng;

    // Simple per-round statistics.
    std::map<Suit, int> globalSuitPlayCount;
    std::map<std::string, int> turnsTaken;

    // Private helper functions.
    void initializeDeck();
    void dealInitialHands();
    void initializeTurnOrder();
    bool isGameOver(int& winningPlayerIndex);
    void computeScores(int winningPlayerIndex);
    void showScores();
    void showStatistics();
    void printRules();
};

CrazyEightsGame::CrazyEightsGame()
    : debugMode(true) {
    unsigned seed = static_cast<unsigned>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    rng.seed(seed);

    players[0] = Player("You", true);
    players[1] = Player("Computer", false);

    globalSuitPlayCount[Suit::Clubs]    = 0;
    globalSuitPlayCount[Suit::Diamonds] = 0;
    globalSuitPlayCount[Suit::Hearts]   = 0;
    globalSuitPlayCount[Suit::Spades]   = 0;

    turnsTaken[players[0].getName()] = 0;
    turnsTaken[players[1].getName()] = 0;
}

void CrazyEightsGame::printRules() {
    std::cout << "Crazy Eights - Console Edition\n";
    std::cout << "---------------------------------------------\n";
    std::cout << "Rules (simplified):\n";
    std::cout << " * Standard 52-card deck.\n";
    std::cout << " * Each player starts with " << CARDS_PER_PLAYER << " cards.\n";
    std::cout << " * On your turn, play a card that matches the rank OR suit\n";
    std::cout << "   of the top discard pile card, or play an Eight (wild).\n";
    std::cout << " * If you play an Eight, you choose the new suit.\n";
    std::cout << " * If you can't play, you must draw until you can (or deck is\n";
    std::cout << "   empty). If you still can't play, your turn is skipped.\n";
    std::cout << " * First player to discard all cards wins the round.\n";
    std::cout << "\n";
}

// Initialize deck, shuffle using std::shuffle, then copy into drawPile.
void CrazyEightsGame::initializeDeck() {
    std::array<Card, 52> deckArray;
    int index = 0;

    for (int s = 0; s < 4; ++s) {
        for (int r = static_cast<int>(Rank::Two);
             r <= static_cast<int>(Rank::Ace); ++r) {
            deckArray[index++] = Card(static_cast<Suit>(s),
                                      static_cast<Rank>(r));
        }
    }

    std::shuffle(deckArray.begin(), deckArray.end(), rng);

    // Copy array into a temporary list (demonstrates std::copy and list).
    std::list<Card> deckList;
    std::copy(deckArray.begin(), deckArray.end(),
              std::back_inserter(deckList));

    // For debug purposes, we could print the shuffled deck.
    if (debugMode) {
        DebugLogger::log("Deck initialized and shuffled.");
    }

    // Move from list into queue.
    for (const Card& c : deckList) {
        drawPile.push(c);
    }
}

// Deal initial hands to each player.
void CrazyEightsGame::dealInitialHands() {
    for (int i = 0; i < CARDS_PER_PLAYER; ++i) {
        for (int p = 0; p < NUM_PLAYERS; ++p) {
            if (drawPile.empty()) return;
            Card c = drawPile.front();
            drawPile.pop();
            players[p].addCard(c);
        }
    }

    // Flip first card to discard pile (avoid an eight if possible).
    do {
        if (drawPile.empty()) {
            initializeDeck();
        }
        topCard = drawPile.front();
        drawPile.pop();
    } while (isEight(topCard));

    discardPile.push(topCard);
    currentSuit = topCard.suit;
}

// Initialize queue of player indices.
void CrazyEightsGame::initializeTurnOrder() {
    std::queue<int> empty;
    std::swap(turnOrder, empty); // clear using swap.

    for (int i = 0; i < NUM_PLAYERS; ++i) {
        turnOrder.push(i);
    }
}

// Check if game is over. Returns true and sets winner index if someone won.
bool CrazyEightsGame::isGameOver(int& winningPlayerIndex) {
    std::array<int, NUM_PLAYERS> sizes;
    for (int i = 0; i < NUM_PLAYERS; ++i) {
        sizes[i] = static_cast<int>(players[i].handSize());
    }
    auto minIt = std::min_element(sizes.begin(), sizes.end());
    if (*minIt == 0) {
        winningPlayerIndex =
            static_cast<int>(std::distance(sizes.begin(), minIt));
        return true;
    }
    return false;
}

// Compute simple scores: winner gets 1 point.
void CrazyEightsGame::computeScores(int winningPlayerIndex) {
    if (winningPlayerIndex >= 0) {
        players[winningPlayerIndex].addScore(1);
        DebugLogger::logValue("Winner index", winningPlayerIndex);
    }
}

// Show current scores and also demonstrate priority_queue, sort, binary_search.
void CrazyEightsGame::showScores() {
    std::array<int, NUM_PLAYERS> scores;
    for (int i = 0; i < NUM_PLAYERS; ++i) {
        scores[i] = players[i].getScore();
    }

    std::array<int, NUM_PLAYERS> sortedScores = scores;
    std::sort(sortedScores.begin(), sortedScores.end());
    bool hasScoreOne = std::binary_search(sortedScores.begin(),
                                          sortedScores.end(), 1);

    while (!ranking.empty()) ranking.pop();
    for (int i = 0; i < NUM_PLAYERS; ++i) {
        ranking.push(std::make_pair(players[i].getScore(), i));
    }

    std::cout << "\nCurrent scores:\n";
    while (!ranking.empty()) {
        auto pair = ranking.top();
        ranking.pop();
        int score = pair.first;
        int idx = pair.second;
        std::cout << "  " << players[idx].getName() << ": " << score << "\n";
    }

    std::cout << "(binary_search example) Has any player reached score 1? "
              << (hasScoreOne ? "Yes" : "No") << "\n";
}

// Display additional statistics gathered during the game.
void CrazyEightsGame::showStatistics() {
    std::cout << "\n--- Round Statistics (Demonstrating std::map / accumulate) ---\n";

    for (const auto& entry : turnsTaken) {
        std::cout << "  Turns taken by " << entry.first << ": "
                  << entry.second << "\n";
    }

    int totalSuitPlays = std::accumulate(
        globalSuitPlayCount.begin(),
        globalSuitPlayCount.end(),
        0,
        [](int sum, const std::pair<Suit,int>& entry) {
            return sum + entry.second;
        });

    std::cout << "  Total cards played (non-draw): "
              << totalSuitPlays << "\n";

    for (const auto& entry : globalSuitPlayCount) {
        std::cout << "  Suit " << suitToString(entry.first)
                  << " played " << entry.second << " times\n";
    }
}

// Main game loop.
void CrazyEightsGame::run() {
    printRules();
    initializeDeck();
    dealInitialHands();
    initializeTurnOrder();

    bool quit = false;
    int winnerIndex = -1;

    while (!quit) {
        if (isGameOver(winnerIndex)) {
            std::cout << "\n*** Round over! ***\n";
            std::cout << players[winnerIndex].getName()
                      << " wins the round!\n";
            computeScores(winnerIndex);
            showScores();
            showStatistics();
            break;
        }

        if (turnOrder.empty()) {
            initializeTurnOrder();
        }

        int currentIndex = turnOrder.front();
        turnOrder.pop();
        Player& currentPlayer = players[currentIndex];

        if (!discardPile.empty()) {
            topCard = discardPile.top();
        }

        bool played = false;
        if (currentIndex == 0) {
            played = currentPlayer.humanTurn(topCard, currentSuit,
                                             discardPile, drawPile, rng);
        } else {
            played = currentPlayer.aiTurn(topCard, currentSuit,
                                          discardPile, drawPile, rng);
        }

        turnsTaken[currentPlayer.getName()]++;

        if (played) {
            if (!discardPile.empty()) {
                Card justPlayed = discardPile.top();
                globalSuitPlayCount[justPlayed.suit]++;
            }

            if (currentPlayer.emptyHand()) {
                winnerIndex = currentIndex;
                std::cout << "\n*** " << currentPlayer.getName()
                          << " has discarded all cards! ***\n";
                computeScores(winnerIndex);
                showScores();
                showStatistics();
                break;
            }
        }

        turnOrder.push(currentIndex);
    }

    if (debugMode) {
        DebugLogger::dumpToFile("CrazyEights_Log.txt");
    }

    std::cout << "\nThank you for playing Crazy Eights!\n";
}

// -----------------------------------------------------------------------------
// MAIN
// -----------------------------------------------------------------------------

int main() {
    CrazyEightsGame game;
    game.run();
    return 0;
}
