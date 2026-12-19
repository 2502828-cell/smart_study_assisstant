#pragma once
#include "storage.h"
#include "search.h"

struct card {
    string key, course;
    int paragraph_number;
    string sentence, blanked, answer;
};

dynamic_array<card> cards;
hash_map<string, int> card_position;
string last_card_key;

dynamic_array<string> split_sentences(const string& text) {
    dynamic_array<string> sentences;
    string current;
    for (size_t i = 0; i < text.size(); i++) {
        current += text[i];
        bool ends = text[i] == '.' || text[i] == '!' || text[i] == '?';
        bool followed_by_break = i + 1 == text.size() || text[i + 1] == ' ';
        if (ends && followed_by_break) { sentences.push_back(trim(current)); current.clear(); }
    }
    if (!trim(current).empty()) sentences.push_back(trim(current));
    return sentences;
}

string strip_article(const string& text) {
    string lower = to_lower(text);
    const char* articles[] = {"a ", "an ", "the "};
    for (const char* article : articles) {
        string start = article;
        if (lower.rfind(start, 0) == 0) return trim(text.substr(start.size()));
    }
    return text;
}

bool ends_like_adverb(const string& word) {
    return word == "always" || word == "also" || word == "never" || word == "often" || word == "usually" ||
           (word.size() > 3 && word.substr(word.size() - 2) == "ly");
}

bool starts_with_pronoun(const string& term) {
    dynamic_array<string> words = split_words(term);
    if (words.empty()) return true;
    const char* pronouns[] = {"it", "this", "that", "these", "those", "they", "he", "she", "we", "you", "there", "which"};
    for (const char* pronoun : pronouns) if (words[0] == pronoun) return true;
    return false;
}

bool make_card(const string& sentence, string& blanked, string& answer) {
    dynamic_array<string> words = split_words(sentence);
    if (words.size() < 5) return false;
    string lower = to_lower(sentence);
    const char* verbs[] = {" is ", " are ", " means ", " describes ", " measures ", " stores ", " gives ", " finds ",
                           " performs ", " uses ", " contains ", " holds ", " controls ", " executes ", " provides ",
                           " allows ", " helps ", " returns ", " represents ", " defines "};
    size_t at = string::npos;
    for (const char* verb : verbs) {
        size_t found = lower.find(verb);
        if (found != string::npos && found < at) at = found;
    }
    if (at != string::npos && at <= 40) {
        string term_text = trim(sentence.substr(0, at));
        size_t keep = term_text.size();
        size_t last_space = term_text.rfind(' ');
        if (last_space != string::npos && ends_like_adverb(to_lower(term_text.substr(last_space + 1)))) {
            keep = last_space;
            term_text = trim(term_text.substr(0, keep));
        }
        string term = strip_article(term_text);
        if (starts_with_pronoun(term)) return false;
        if (!term.empty() && term.find(',') == string::npos && split_words(term).size() <= 4) {
            answer = term;
            blanked = "_____" + sentence.substr(keep);
            return true;
        }
    }
    if (words.size() < 8) return false;
    string longest;
    for (auto& word : words)
        if (!is_stop_word(word) && word.size() >= 7 && word.size() > longest.size()) longest = word;
    if (longest.empty()) return false;
    size_t found = lower.find(longest);
    answer = longest;
    blanked = sentence.substr(0, found) + "_____" + sentence.substr(found + longest.size());
    return true;
}

void build_cards() {
    cards.clear();
    card_position.clear();
    for (auto& item : paragraphs) {
        dynamic_array<string> sentences = split_sentences(item.text);
        for (size_t i = 0; i < sentences.size(); i++) {
            string blanked, answer;
            if (!make_card(sentences[i], blanked, answer)) continue;
            card new_card{item.course + "|" + to_string(item.number) + "|" + to_string(i), item.course, item.number, sentences[i], blanked, answer};
            card_position[new_card.key] = (int)cards.size();
            cards.push_back(new_card);
        }
    }
}

string normalize_answer(const string& text) {
    string cleaned;
    for (char c : text) cleaned += isalnum((unsigned char)c) ? (char)tolower((unsigned char)c) : ' ';
    return strip_article(without_commas(cleaned));
}

bool answer_is_correct(const string& typed, const string& answer) {
    string typed_clean = normalize_answer(typed), answer_clean = normalize_answer(answer);
    return !typed_clean.empty() && typed_clean.find(answer_clean) != string::npos;
}

int times_wrong(const string& key) { return wrong_counts.has(key) ? wrong_counts[key] : 0; }
int times_right(const string& key) { return right_counts.has(key) ? right_counts[key] : 0; }

int pick_card(const string& course) {
    priority_heap<pair_of<int, int>> most_needed;
    for (size_t i = 0; i < cards.size(); i++) {
        if (!course.empty() && cards[i].course != course) continue;
        if (cards[i].key == last_card_key) continue;
        int wrong = times_wrong(cards[i].key), right = times_right(cards[i].key);
        int need = (wrong + right == 0) ? 2 : wrong * 3 - right;
        most_needed.push(make_pair_of(need, -(int)i));
    }
    if (most_needed.empty()) {
        if (last_card_key.empty()) return -1;
        last_card_key.clear();
        return pick_card(course);
    }
    return -most_needed.top().second;
}

void record_answer(int position, bool correct) {
    string key = cards[position].key;
    log_study(cards[position].course);
    if (correct) right_counts[key]++;
    else wrong_counts[key]++;
    last_card_key = key;
    save_quiz_scores();
}

string weakest_course() {
    hash_map<string, int> wrong_by_course;
    for (auto& item : cards) wrong_by_course[item.course] += times_wrong(item.key);
    string weakest;
    int most = 0;
    for (auto& course : wrong_by_course.keys())
        if (wrong_by_course[course] > most) { most = wrong_by_course[course]; weakest = course; }
    return weakest;
}

dynamic_array<int> weak_card_positions(int how_many) {
    priority_heap<pair_of<int, int>> worst;
    for (size_t i = 0; i < cards.size(); i++) {
        int need = times_wrong(cards[i].key) * 3 - times_right(cards[i].key);
        if (times_wrong(cards[i].key) > 0 && need > 0) worst.push(make_pair_of(need, -(int)i));
    }
    dynamic_array<int> positions;
    while (!worst.empty() && (int)positions.size() < how_many) {
        positions.push_back(-worst.top().second);
        worst.pop();
    }
    return positions;
}

string quiz_accuracy_text() {
    int right_total = 0, wrong_total = 0;
    for (auto& item : cards) {
        right_total += times_right(item.key);
        wrong_total += times_wrong(item.key);
    }
    int answered = right_total + wrong_total;
    if (answered == 0) return "You have not answered any questions yet.";
    return "You answered " + to_string(answered) + " questions and got " + format_decimal(100.0 * right_total / answered, 0) + "% right.";
}

string quiz_summary() {
    if (cards.empty()) return "No practice questions yet. Add notes with full sentences, like: A stack is a structure where the last item added is removed first.";
    int wrong_total = 0;
    for (auto& item : cards) wrong_total += times_wrong(item.key);
    string text = to_string(cards.size()) + " practice questions are ready from your notes.";
    string weakest = weakest_course();
    if (!weakest.empty()) text += " You miss most in " + weakest + " (" + to_string(wrong_total) + " wrong answers so far).";
    return text;
}
