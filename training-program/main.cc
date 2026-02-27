#include <iostream>
#include <vector>
#include <iterator>
#include <array>
#include <initializer_list>
#include <random>
#include <algorithm>
#include <map>
#include <string>
#include <limits>


#define DECK_SIZE 52
#define DECKS_IN_USE 2
int const MAX_CARDS = DECK_SIZE * DECKS_IN_USE;

#define DEALER true
#define DEALER_STOP_VALUE 17
#define PLAYER false
#define PLAYER_AMOUNT 10

#define NO_WIN 0
#define PUSH 1
#define PAYOUT 2

std::initializer_list<char> const SORTED_DECK 
{
    'A', 'A', 'A', 'A',  // ace
    'K', 'K', 'K', 'K',  // king
    'Q', 'Q', 'Q', 'Q',  // queen
    'J', 'J', 'J', 'J',  // jack
    'T', 'T', 'T', 'T',  // 10
    '9', '9', '9', '9',  // 9
    '8', '8', '8', '8',  // and so on... 
    '7', '7', '7', '7', 
    '6', '6', '6', '6', 
    '5', '5', '5', '5', 
    '4', '4', '4', '4', 
    '3', '3', '3', '3', 
    '2', '2', '2', '2'
};

std::map<char, int> const card_value_lookup
{
    {'A', 11},  // Ace (can also be 1, handle separately)
    {'K', 10},  // King
    {'Q', 10},  // Queen
    {'J', 10},  // Jack
    {'T', 10},  // Ten
    {'9', 9},
    {'8', 8},
    {'7', 7},
    {'6', 6},
    {'5', 5},
    {'4', 4},
    {'3', 3},
    {'2', 2}
};

void clear_screen()
{
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");  // Linux/Mac
    #endif
}


class Deck
{
public:
    Deck()
    : cards{SORTED_DECK}, curr{std::begin(cards)}, cards_left{DECK_SIZE * DECKS_IN_USE}
    {
        if (DECKS_IN_USE > 1)
        {
            for(int i{1}; i < DECKS_IN_USE; i++) cards.insert(cards.end(), SORTED_DECK);
        }
        shuffle();
    }
    void shuffle()
    {
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(std::begin(cards), std::end(cards), g);
        curr = std::begin(cards);
        cards_left = MAX_CARDS;
    }
    char draw()
    {
        char card{*(curr++)};
        if(cards_left == 20) shuffle();
        else cards_left--;
        return card;
    }
    void print()
    {
        std::cout << "There are " << cards_left << " left in the deck" << std::endl;
    }

private:
    std::vector<char> cards;
    std::vector<char>::iterator curr;
    int cards_left;
};

template <bool T>
struct BlackJackHand
{
    void reset()
    {
        cards.clear();
        state = "";
        hand_value = 0;
    }

    void calc_hand_value(bool reveal)
    {
        hand_value = 0;
        int ace_count = 0;
        
        for(int i{}; i < cards.size(); i++)
        {
            // Skip dealer's hole card (second card) when not revealed
            if(i == 1 && is_dealer && !reveal) 
            {
                continue;  // Skip this card entirely
            }
            
            if(cards[i] == 'A') ace_count++;
            hand_value += card_value_lookup.at(cards[i]);
        }
        
        // Convert Aces from 11 to 1 as needed to avoid busting
        while(hand_value > 21 && ace_count > 0)
        {
            hand_value -= 10;  // Change one Ace from 11 to 1
            ace_count--;
        }
        
        if(hand_value == 21 && cards.size() == 2) state = "Black Jack";
        else if(hand_value > 21) state = "Bust";
        else state = "";
    }

    void print(bool my_turn, std::string player_id, int payout)
    {
        std::cout << (my_turn ? "-> " : "   ") << player_id << " cards: ( ";
        for(int i{}; i < cards.size(); i++)
        {
            std::cout << ((i == 1 && is_dealer && !my_turn) ? 'x' : cards[i]) << " ";
        }
        std::cout << ") CV: " << hand_value << " " << state;
        if(payout == PUSH) std::cout << " -- PUSH";
        else if (payout == PAYOUT) std::cout << " -- PAYOUT";
        else if (payout == NO_WIN)std::cout << " -- NO WIN";
        std::cout << std::endl;
    }

    std::vector<char> cards;
    bool is_dealer = T;
    int hand_value;
    std::string state = "";
};

class GameState{
public:
    GameState()
    : deck{}, players{}, dealer{}
    {};

    void start_round()
    {
        for(auto& player : players)
        {
            player.reset();
            player.cards.push_back(deck.draw());
        }
        dealer.reset();
        dealer.cards.push_back(deck.draw());
        for(auto& player : players)
        {
            player.cards.push_back(deck.draw());
            player.calc_hand_value(false);
        }
        dealer.cards.push_back(deck.draw());
        dealer.calc_hand_value(false);
    }

    char query_play(int current_player)
    {
        char c;
        if(players[current_player].state != "") return ' ';
        std::cout << "Hit(h) or Stay(s): ";
        std::cin >> c;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // Clear buffer
        return c;
    }

    void player_hit(int current_player)
    {
        players[current_player].cards.push_back(deck.draw());
        players[current_player].calc_hand_value(false);
    }

    void player_stay(int current_player)
    {
        players[current_player].state = "Stayed";
    }

    void play_dealer()
    {
        dealer.calc_hand_value(true);
        print(true, -1);
        while(dealer.hand_value < DEALER_STOP_VALUE)
        {
            dealer.cards.push_back(deck.draw());
            dealer.calc_hand_value(true);
            dealer.print(true, "dealer", false);
        }
    }

    void finish()
    {
        clear_screen();
        for(int i{}; i < PLAYER_AMOUNT; i++)
        {
            players[i].print(-1, "player " + std::to_string(i), _check_payout(players[i]));
        }
        dealer.print(true, "dealer", -1);
        std::cin.get();
    }
    

    void print(bool reveal, int current_player)
    {
        clear_screen();
        deck.print();
        for(int i{}; i < PLAYER_AMOUNT; i++)
        {
            players[i].print(i == current_player, "player " + std::to_string(i), -1);
        }
        dealer.print(reveal, "dealer", -1);
    }

private:

    int _check_payout(BlackJackHand<PLAYER> const & player)
    {
        std::string pst = player.state;
        std::string dst = dealer.state;
        if(pst == "Bust") return NO_WIN;
        if(dst == "Bust") return PAYOUT;
        if(player.hand_value == dealer.hand_value) return PUSH;
        else if (player.hand_value > dealer.hand_value) return PAYOUT;
        else return NO_WIN;
    }

    Deck deck;
    std::array<BlackJackHand<PLAYER>, PLAYER_AMOUNT> players;
    BlackJackHand<DEALER> dealer;
};


int main()
{
    GameState gs{};
    char input{};
    bool exiting{false};
    while(!exiting)
    {
        gs.start_round();
        for(int i{}; i < PLAYER_AMOUNT; i++)
        {
            while(!exiting)
            {
                gs.print(false, i);
                
                // Check if player is already done (bust/blackjack)
                char action = gs.query_play(i);
                if(action == ' ') break;  // Move to next player
                
                switch (action)
                {
                case 'h': // hit
                    gs.player_hit(i);
                    break;
                case 's': // stay
                    gs.player_stay(i);
                    break;
                case 'q': // quit
                    exiting = true;
                    break;
                default:
                    break;
                }
                
                // Exit after stay or quit
                if(action == 's' || action == 'q') break;
            }
        }
        
        // Dealer's turn
        if(!exiting)
        {
            gs.play_dealer();
            gs.finish();
            // Add dealer logic here
            char tmp;
            std::cin >> tmp;
        }
    }
    std::cout << "Training program exiting cleanly" << std::endl;
    return 0;
}