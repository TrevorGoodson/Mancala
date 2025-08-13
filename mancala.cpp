#include <vector>
#include <iostream>
#include <string>
#include <queue>
#include <set>
#include <iomanip>
#include <chrono>
#include <string>
#include <windows.h>
using namespace std;

class Mancala {
public:
    Mancala(int i_board_size, int num_start_rocks, int i_game_mode);
    bool input_move(int cup);
    bool input_cheat_move(char option);
    void print_board();
    void update_display();
    void calculate_moves();
    void switch_turn();
    void print_possible_moves();
    void print_prompt();
    void print_result();
    void set_custom_board(vector<int> input_board);
    bool is_game_done();
private:
    enum {
        GAME_OVER = -1,
        CAPTURE = 0,
        AVALANCHE = 1
    };

    vector<string> char_key = {"╭", "╮", "╯", "╰", "┼", "├", "┴", "┤", "┬", "│", "─", "#"};
    //vector<string> char_key = {"+", "+", "+", "+", "+", "+", "+", "+", "+", "|", "-", "#"};

    int board_size;
    int game_mode; //0 for capture, 1 for avalanche
    int p1_cup;
    int p2_cup;
    int p_cup;  //current player's cup
    int turn;
    int cup_display_width;
    int cheat_move_progress;
    int animation_delay;
    vector<int> board;
    vector<int> display_board;
    bool excess_printed;
    vector<int> db_coords = {5,2};
    vector<int> prompt_coords = {12,1};
    vector<int> moves_coords = {14,1};
    vector<int> temp_cup_coords = {1,7};
    vector<int> rule_coords = {2, 14};
    vector<int> cheat_moves;
    priority_queue<pair <int, vector<int>>> possible_moves;
    priority_queue<pair <int, vector<int>>> ending_moves;
    vector<pair <int, vector<int>>> printed_moves;
    int do_move(int cup_num, bool animated);
    void calc_moves_rec(vector<int> temp_board, vector<int>& current_moves);
    bool check_for_rocks(vector<int> board_1) const;
    void set_display_width();
    void set_display_board();
    string set_to_width(string a);
    string set_to_width(int a);
    string find_corner_character(int row, int column);
    string find_span_characters(int row, int column, int& board_index);
    int input_to_index(int cup);
    void print_temp_cup();
    void clear_temp_cup();
    void update_temp_cup(int a);
    void highlight_cup(int index, bool unhighlight);
    void print_rule(int rule_type);
    void clear_rule();
    void print_cheat_moves();
    void update_cheat_move_display();
    void clear_cheat_move_display();
};

void clear_screen() {
    //OS specific function
    system("cls");
}

inline void move_cursor_to(int x, int y) {
    cout << "\033[" << x << ";" << y << "H";
}

inline void move_cursor_to(vector<int> coords) {
    cout << "\033[" << coords[0] << ";" << coords[1] << "H";
}

template<class T>
bool find(vector<T> v, T a) {
    for (T i : v) {
        if (i == a) {
            return true;
        }
    }
    return false;
}

void wait(int time) {
    //May not work on an apple
    auto start_time = chrono::high_resolution_clock::now();
    auto end_time = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::microseconds>(end_time - start_time);
    do {
        end_time = chrono::high_resolution_clock::now();
        duration = chrono::duration_cast<chrono::microseconds>(end_time - start_time);

    } while (duration.count() < time);
}

/*
Index of the Mancala board:

             player 1's side
╭────┬────┬────┬────┬────┬────┬────┬────╮
│    │  5 │  4 │  3 │  2 │  1 │  0 │    │
│  6 ├────┼────┼────┼────┼────┼────┤ 13 │
│    │  7 │  8 │  9 │ 10 │ 11 │ 12 │    │
╰────┴────┴────┴────┴────┴────┴────┴────╯
             player 2's size
*/

int main() {
    SetConsoleOutputCP(CP_UTF8);
    clear_screen();

    const int game_mode = 1; //0 for capture, 1 for avalanche
    const int board_size = 6;
    const int num_start_rocks = 4; 
    string error_message = "Error: invalid input";

    Mancala letsplay(board_size, num_start_rocks, game_mode);
    letsplay.print_board();
    string input;

    while (letsplay.is_game_done()) {
        letsplay.print_prompt();
        if (!input.empty()) {
            cout << string(input.size(), ' ') << "\033[" << input.size() << "D";
        }
        getline(cin, input);

        if (input == "cheat") {
            letsplay.calculate_moves();
            letsplay.print_possible_moves();
            continue;
        }
        if (input.size() == 1 && letsplay.input_cheat_move(input[0])) {
            continue;
        }
        try {
            if (!letsplay.input_move(stoi(input))) {
                cout << error_message << "\033[A\r";
            }
            else {
                cout << string(error_message.size(), ' ') << "\033[A\r";
            }
        }
        catch (const invalid_argument& e) {
            cout << error_message << "\033[A\r";
        }
        letsplay.update_display();
    }

    letsplay.print_result();

    return 0;
}

Mancala::Mancala(int i_board_size, int num_start_rocks, int i_game_mode) : 
board_size((i_board_size > 0) ? i_board_size : 1),
game_mode(i_game_mode),
p1_cup(board_size),
p2_cup(board_size * 2 + 1),
p_cup(p1_cup),
turn(1),
cup_display_width(0),
cheat_move_progress(0),
animation_delay(300000),
cheat_moves(0),
board(board_size * 2 + 2, num_start_rocks),
display_board(0),
excess_printed(false),
possible_moves(),
ending_moves() {
    board[p1_cup] = 0;
    board[p2_cup] = 0;
}

int Mancala::do_move(int cup_num, bool animated) {
    if (excess_printed && animated) {
        clear_screen();
        print_board();
        print_temp_cup();
        if (!cheat_moves.empty()) {
            print_cheat_moves();
            update_cheat_move_display();
        }
        excess_printed = false;
    }
    if (animated) {
        highlight_cup(cup_num, false);
    }

    int num_rocks = board[cup_num];
    board[cup_num] = 0;
    int first_cup = cup_num;


    for (int i = num_rocks; i > 0; --i) {
        if (animated) {
            update_display();
            update_temp_cup(i);
            wait(animation_delay);
        }
        ++cup_num;
        if (turn == 1 && cup_num == p2_cup) {
            cup_num = 0;
        }
        if (turn == 2) {
            if (cup_num == p1_cup)
                ++cup_num;
            if (cup_num == board.size())
                cup_num = 0;
        }
        ++board[cup_num];
    }

    if (animated) {
        update_display();
        update_temp_cup(0);
        highlight_cup(first_cup, true);
        clear_rule();
    }

    int op_cup;

    switch (game_mode) {
        case CAPTURE:
            if (cup_num == p_cup || board[cup_num] != 1) {
                break;
            }
            op_cup = board.size() - 2 - cup_num;
            if (board[op_cup] != 0) {
                board[p1_cup] += board[op_cup] + board[cup_num];
                board[cup_num] = 0;
                board[op_cup] = 0;
                if (animated) {
                    wait(animation_delay);
                    print_rule(2);
                    update_display();
                }
            }
            break;
        case AVALANCHE:
            if (cup_num != p_cup && board[cup_num] > 1) {
                if (animated) {
                    print_rule(1);
                }
                return do_move(cup_num, animated);
            }
            break;
        default:
            move_cursor_to(prompt_coords);
            cout << "Error: Unknown game mode." << endl;
            exit(1);
            break;
    }

    if (animated) {
        if (cheat_move_progress == cheat_moves.size()) {
            clear_temp_cup();
        }
        if (cup_num == p_cup) {
            print_rule(0);
        }
    }

    return cup_num;
}

bool Mancala::input_move(int cup) {
    if (cup > board_size || cup < 1) {
        return false;
    }
    cup = input_to_index(cup);
    if (board[cup] == 0) {
        return false;
    }
    int last_cup = do_move(cup, true);
    if (last_cup != p_cup) {
        switch_turn();
    }
    return true;
}

bool Mancala::input_cheat_move(char option) {
    option -= 'a';
    if (option < 0 || option >= printed_moves.size()) {
        return false;
    }
    cheat_move_progress = 0;
    cheat_moves = printed_moves[option].second;
    if (cheat_moves.back() == GAME_OVER) {
        cheat_moves.pop_back();
    }
    for (int i = 0; i < cheat_moves.size(); ++i) {
        do_move(input_to_index(printed_moves[option].second[i]), true);
        update_cheat_move_display();
    }

    clear_cheat_move_display();
    cheat_moves.clear();
    switch_turn();
    return true;
}

void Mancala::print_board() {
    if (cup_display_width == 0) {
        set_display_width();
    }
    set_display_board();
    int db_index = 0; //stands for Display Board index

    if (db_coords[0] > 1) {
        move_cursor_to(db_coords[0] - 1, db_coords[1]);
        cout << "P 1:" << string(cup_display_width, ' ');
        for (int i = 1; i <= board_size; ++i) {
            cout << set_to_width(i) << ' ';
        }
    }

    for (int row_num = 0; row_num < 5; ++row_num) {
        move_cursor_to(db_coords[0] + row_num, db_coords[1]);
        for (int column_num = 0; column_num < board_size + 2 + 1; ++column_num) { //The extra +1 is for the right-most border
            cout << find_corner_character(row_num, column_num);

            if (column_num != board_size + 2) {
                cout << find_span_characters(row_num, column_num, db_index);
            }
        }
    }

    move_cursor_to(db_coords[0] + 5, db_coords[1]);
    cout << "P 2:" << string(cup_display_width, ' ');
    for (int i = board_size; i >= 1; --i) {
        cout << set_to_width(i) << ' ';
    }
}

void Mancala::update_display() {
    set_display_board();
    int row = 1;
    int db_index = 0; //display board index

    move_cursor_to(db_coords[0] + row++, db_coords[1] + cup_display_width + 4);
    for (int i = 0; i < board_size; ++i) {
        cout << set_to_width(display_board[db_index++]) << "\033[C" << flush;
    }

    move_cursor_to(db_coords[0] + row++, db_coords[1] + 1);
    cout << set_to_width(display_board[db_index++]);
    cout << "\033[" << (cup_display_width + 3) * board_size + 1 << "C";
    cout << set_to_width(display_board[db_index++]);

    move_cursor_to(db_coords[0] + row, db_coords[1] + cup_display_width + 4);
    for (int i = 0; i < board_size; ++i) {
        cout << set_to_width(display_board[db_index++]) << "\033[C";
    }

    move_cursor_to(prompt_coords);
}

void Mancala::calculate_moves() {
    while (!possible_moves.empty()) {
        possible_moves.pop();
    }
    vector<int> temp_board = board;
    vector<int> move_list;
    calc_moves_rec(board, move_list);
    board = temp_board;
}

void Mancala::calc_moves_rec(vector<int> temp_board, vector<int>& current_moves) {
    if (!check_for_rocks(temp_board)) { //base case: there are no rocks left on the current player's side
        vector<int> moves = current_moves;
        moves.push_back(GAME_OVER);
        ending_moves.push({board[p_cup], moves});
        possible_moves.push({board[p_cup], moves});
        return;
    }

    for (int i = board_size; i > 0; --i) {
        if (temp_board[input_to_index(i)] == 0) { //base case: there are no rocks in the current cup
            continue;
        }

        vector<int> this_move = current_moves; //creates a copy of the inherited move set
        this_move.push_back(i);
        board = temp_board;
        int last_rock = do_move(input_to_index(i), false);

        //recursive step: if you do another turn if the last rock lands in your cup
        if (last_rock == p_cup) {
            calc_moves_rec(board, this_move);
        }
        else { //base case: the last rock lands in an empty cup
            possible_moves.push({board[p_cup], this_move});
        }
        
    }
}

void Mancala::switch_turn() {
    turn = (turn == 1) ? 2 : 1;
    p_cup = (turn == 1) ? p1_cup : p2_cup;
}

void Mancala::print_possible_moves() {
    enum {
        NUM_POSSIBILITIES = 10
    };

    move_cursor_to(moves_coords);
    printed_moves.clear();

    cout << "Total number of possible moves: " << possible_moves.size() << "\n\n";
    cout << "Rocks in cup: | Moves:" << endl;

    int num_rocks;
    vector<int> moves;

    for (int j = 0; j < NUM_POSSIBILITIES; ++j) {
        while (!ending_moves.empty() && ending_moves.top().first - board[p2_cup] <= 0) { //removes sure endings where you'd lose
            ending_moves.pop();
        }
        if (!ending_moves.empty()) {
            num_rocks = ending_moves.top().first;
            moves = ending_moves.top().second;
            printed_moves.push_back(ending_moves.top());
            ending_moves.pop();
        }
        else if (!possible_moves.empty()) {
            while (find(printed_moves, possible_moves.top())) {
                possible_moves.pop();
            }
            if (possible_moves.empty()) {
                break;
            }
            num_rocks = possible_moves.top().first;
            moves = possible_moves.top().second;
            printed_moves.push_back(possible_moves.top());
            possible_moves.pop();
        }
        else {
            break;
        }

        cout << char('a' + j) << ")";
        cout << setw(11) << num_rocks << " | ";
        for (auto i : moves) {
            if (i == GAME_OVER) {
                cout << "[end]";
                continue;
            }
            cout << i << " ";
        }
        cout << endl;
    }
    cout << endl;

    excess_printed = true;
}

void Mancala::print_prompt() {
    move_cursor_to(prompt_coords);
    cout << "Player " << turn << "'s turn: ";
    excess_printed = true;
}

void Mancala::print_result() {
    clear_rule();
    move_cursor_to(prompt_coords);
    int final_score = board[p1_cup] - board[p2_cup];
    if (final_score == 0) {
        cout << "It's a tie!\n";
    }
    else if (final_score > 0) {
        cout << "Player 1 wins!\n";
    }
    else {
        cout << "Player 2 wins!\n";
    }
}

void Mancala::set_custom_board(vector<int> input_board) {
    if (input_board.size() == board.size()) {
        board = input_board;
    }
    else {
        cout << "Invalid custom board." << endl;
    }
}

bool Mancala::is_game_done() {
    bool rocks_side_1 = check_for_rocks(board);
    switch_turn();
    bool rocks_side_2 = check_for_rocks(board);
    switch_turn();
    return (rocks_side_1 && rocks_side_2);
}

bool Mancala::check_for_rocks(vector<int> board_1) const {
    int sum_rocks = 0;
    for (int i = p_cup - 1; i >= (p_cup - board_size); --i) {
        sum_rocks += board_1[i];
    }
    return (sum_rocks > 0);
}

void Mancala::set_display_width() {
    int rock_sum = 0;
    for (int i : board) {
        rock_sum += i;
    }
    string count_string = to_string(rock_sum);
    cup_display_width = count_string.size();
}

void Mancala::set_display_board() {
    display_board.clear();
    for (int i = board_size - 1; i >= 0; --i) {
        display_board.push_back(board[i]);
    }
    display_board.push_back(board[p1_cup]);
    display_board.push_back(board[p2_cup]);
    for (int i = p1_cup + 1; i < p2_cup; ++i) {
        display_board.push_back(board[i]);
    }
}

string Mancala::set_to_width(string a) {
    if (a.size() == 1) {
        return string(cup_display_width + 2, a[0]);
    }
    string output_string;
    for (int i = 0; i < cup_display_width + 2; ++i) {
        output_string += a;
    }
    return output_string;
}

string Mancala::set_to_width(int a) {
    string num_rocks = to_string(a);
    string output_string(cup_display_width - num_rocks.size() + 1, ' ');
    output_string += num_rocks;
    output_string += ' ';
    return output_string;
}

string Mancala::find_corner_character(int row, int column) {
    string border_character;
    switch (row) {
        case 0:
            border_character = (column == 0) ? char_key[0] : ((column == board_size + 2) ? char_key[1] : char_key[8]);
            break;
        case 1:
            //purposeful fallthrough
        case 3:
            border_character = char_key[9];
            break;
        case 2:
            if (column == 0 || column == board_size + 2)
                border_character = char_key[9];
            if (column == 1)
                border_character = char_key[5];
            if (column > 1 && column < board_size + 1)
                border_character = char_key[4];
            if (column == board_size + 1)
                border_character = char_key[7];
            break;
        case 4:
            border_character = (column == 0) ? char_key[3] : ((column == board_size + 2) ? char_key[2] : char_key[6]);
            break;
    }
    return border_character;
}

string Mancala::find_span_characters(int row, int column, int& board_index) {
    string span_string;
    switch(row) {
        case 0:
            //purposeful fallthrough
        case 4:
            span_string = set_to_width(char_key[10]);
            break;
        case 1:
            //purposeful fallthrough
        case 3:
            if (column == 0 || column == board_size + 1) {
                span_string = set_to_width(" ");
            }
            else {
                span_string = set_to_width(display_board[board_index]);
                ++board_index;
            }
            break;
        case 2:
            if (column > 0 && column < board_size + 1) {
                span_string = set_to_width(char_key[10]);
            }
            else {
                span_string = set_to_width(display_board[board_index]);
                ++board_index;
            }
            break;
    }
    return span_string;
}

int Mancala::input_to_index(int cup) {
    cup = board_size - cup;
    if (turn == 2) {
        cup += p1_cup + 1;
    }
    return cup;
}

void Mancala::print_temp_cup() {
    move_cursor_to(temp_cup_coords);
    cout << char_key[0] << set_to_width(char_key[10]) << char_key[1];
    move_cursor_to(temp_cup_coords[0] + 1, temp_cup_coords[1]);
    cout << char_key[9] << set_to_width(" ") << char_key[9];
    move_cursor_to(temp_cup_coords[0] + 2, temp_cup_coords[1]);
    cout << char_key[3] << set_to_width(char_key[10]) << char_key[2];
}

void Mancala::clear_temp_cup() {
    for (int i = 0; i < 3; ++i) {
        move_cursor_to(temp_cup_coords[0] + i, temp_cup_coords[1]);
        cout << "  " << set_to_width(" ");
    }
}

void Mancala::update_temp_cup(int a) {
    move_cursor_to(temp_cup_coords[0] + 1, temp_cup_coords[1] + 1);
    cout << set_to_width(a);
    move_cursor_to(prompt_coords);
}

void Mancala::highlight_cup(int index, bool unhighlight) {
    int display_row;
    int display_column;
    if (index < board_size) {
        display_row = 1;
        display_column = board_size - index;
    }
    else if (index == p1_cup || index == p2_cup) {
        display_row = 2;
        display_column = (index == p1_cup) ? 0 : board_size + 1;
    }
    else {
        display_row = 3;
        display_column = index - board_size;
    }

    //yeah yeah I know this function is ugly
    move_cursor_to(db_coords);
    if (display_row != 1) {
        cout << "\033[" << display_row - 1 << "B";
    }
    cout << "\033[" << display_column * (cup_display_width + 3) << "C";

    if (unhighlight) {
        cout << find_corner_character(display_row - 1, display_column)
             << find_span_characters(display_row - 1, display_column, index)
             << find_corner_character(display_row - 1, display_column + 1);
    }
    else {
        cout << char_key[11] << set_to_width(char_key[11]) << char_key[11];
    }

    cout << "\033[B" << "\033[" << cup_display_width + 4 << "D";

    if (unhighlight) {
        cout << find_corner_character(display_row, display_column)
             << "\033[" << cup_display_width + 2 << "C"
             << find_corner_character(display_row, display_column + 1);
    }
    else {
        cout << char_key[11] << "\033[" << cup_display_width + 2 << "C" << char_key[11];
    }

    cout << "\033[B" << "\033[" << cup_display_width + 4 << "D";

    if (unhighlight) {
        cout << find_corner_character(display_row + 1, display_column)
             << find_span_characters(display_row + 1, display_column, index)
             << find_corner_character(display_row + 1, display_column + 1);
    }
    else {
        cout << char_key[11] << set_to_width(char_key[11]) << char_key[11];
    }
}

void Mancala::print_rule(int rule_type) {
    enum {
        NEW_TURN = 0,
        AVALANCHE = 1,
        CAPTURE = 2
    };

    move_cursor_to(rule_coords);
    switch (rule_type) {
        case NEW_TURN:
            cout << "Extra turn!";
            break;
        case AVALANCHE:
            cout << "Avalanche!";
            break;
        case CAPTURE:
            cout << "Capture!";
            break;
    }
}

void Mancala::clear_rule() {
    move_cursor_to(rule_coords);
    cout << string(11, ' ');
}

void Mancala::print_cheat_moves() {
    move_cursor_to(prompt_coords);
    for (int i = 0; i < cheat_moves.size(); ++i) {
        cout << set_to_width(cheat_moves[i]) << " ";
    }
}

void Mancala::update_cheat_move_display() {
    string point_char = "^";
    move_cursor_to(prompt_coords[0] + 1, prompt_coords[1]);
    cout << string((cup_display_width + 3) * cheat_move_progress + cup_display_width, ' ') << point_char;
    ++cheat_move_progress;
}

void Mancala::clear_cheat_move_display() {
    move_cursor_to(prompt_coords);
    cout << string((cup_display_width + 3) * cheat_moves.size() + cup_display_width, ' ');
    move_cursor_to(prompt_coords[0] + 1, prompt_coords[1]);
    cout << "\033[" << (cup_display_width + 3) * (cheat_move_progress - 1) + cup_display_width << "C" << " ";
}
