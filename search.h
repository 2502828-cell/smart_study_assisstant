#pragma once
#include "storage.h"

hash_set<string> stop_words;

bool is_stop_word(const string& word) {
    if (stop_words.size() == 0) {
        const char* list[] = {
            "a", "an", "the", "is", "are", "was", "were", "of", "to", "in", "on", "and", "or",
            "what", "which", "who", "how", "why", "when", "do", "does", "did", "for", "with",
            "as", "at", "by", "it", "this", "that", "be", "can", "i", "me", "my", "you", "your",
            "about", "from", "tell", "explain", "define", "give", "example", "examples"};
        for (const char* word_in_list : list) stop_words.insert(word_in_list);
    }
    return stop_words.has(word);
}

dynamic_array<string> split_words(const string& text) {
    dynamic_array<string> words;
    string current;
    for (char c : text) {
        if (isalnum((unsigned char)c)) current += (char)tolower((unsigned char)c);
        else if (!current.empty()) { words.push_back(current); current.clear(); }
    }
    if (!current.empty()) words.push_back(current);
    return words;
}

string stem_word(const string& word) {
    if (word.size() > 3 && word.back() == 's' && word[word.size() - 2] != 's') return word.substr(0, word.size() - 1);
    return word;
}

hash_map<string, dynamic_array<int>> word_index;

void build_word_index() {
    word_index.clear();
    for (size_t i = 0; i < paragraphs.size(); i++) {
        hash_set<string> seen;
        for (auto& raw_word : split_words(paragraphs[i].text)) {
            if (is_stop_word(raw_word)) continue;
            string word = stem_word(raw_word);
            if (seen.insert(word)) word_index[word].push_back((int)i);
        }
    }
}

struct search_hit { int score; int paragraph_id; };

dynamic_array<search_hit> search_notes(const string& question, int how_many) {
    hash_map<int, int> scores;
    hash_set<string> used;
    for (auto& raw_word : split_words(question)) {
        if (is_stop_word(raw_word)) continue;
        string word = stem_word(raw_word);
        if (!used.insert(word)) continue;
        dynamic_array<int>* found = word_index.find(word);
        if (!found) continue;
        for (int id : *found) scores[id]++;
    }
    priority_heap<pair_of<int, int>> best;
    for (auto& id : scores.keys()) best.push(make_pair_of(scores[id], -id));
    dynamic_array<search_hit> hits;
    while (!best.empty() && (int)hits.size() < how_many) {
        hits.push_back({best.top().first, -best.top().second});
        best.pop();
    }
    return hits;
}
