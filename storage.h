#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include "data_structures.h"
using namespace std;
namespace fs = std::filesystem;

const string vault_folder = "vault";

struct paragraph { string course; int number; string text; };
struct deadline { string date, course, title; bool done; };
struct topic { string name; bool done; string date; };
struct action { string type, key; };

dynamic_array<paragraph> paragraphs;
dynamic_array<deadline> deadlines;
hash_map<string, dynamic_array<topic>> syllabus;
dynamic_array<pair_of<string, string>> study_log;
hash_map<string, string> settings;
hash_map<string, int> wrong_counts;
hash_map<string, int> right_counts;
linked_stack<action> undo_stack;

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

string to_lower(string text) {
    for (char& c : text) c = (char)tolower((unsigned char)c);
    return text;
}

string without_commas(string text) {
    string result;
    for (char c : text) {
        if (c == ',' || c == '\n' || c == '\r') c = ' ';
        if (c == ' ' && !result.empty() && result.back() == ' ') continue;
        result += c;
    }
    return trim(result);
}

dynamic_array<string> split_csv(const string& line) {
    dynamic_array<string> parts;
    string item;
    stringstream stream(line);
    while (getline(stream, item, ',')) parts.push_back(item);
    if (!line.empty() && line.back() == ',') parts.push_back("");
    return parts;
}

string format_decimal(double value, int decimals) {
    char buffer[64];
    snprintf(buffer, sizeof buffer, "%.*f", decimals, value);
    return buffer;
}

string today() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    char buffer[16];
    strftime(buffer, sizeof buffer, "%Y-%m-%d", local);
    return buffer;
}

bool valid_date(const string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    const int digit_positions[] = {0, 1, 2, 3, 5, 6, 8, 9};
    for (int i : digit_positions)
        if (!isdigit((unsigned char)date[i])) return false;
    int month = stoi(date.substr(5, 2)), day = stoi(date.substr(8, 2));
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}

time_t date_to_time(const string& date) {
    tm parts = {};
    parts.tm_year = stoi(date.substr(0, 4)) - 1900;
    parts.tm_mon = stoi(date.substr(5, 2)) - 1;
    parts.tm_mday = stoi(date.substr(8, 2));
    parts.tm_hour = 12;
    return mktime(&parts);
}

long days_since(const string& date) {
    double seconds = difftime(date_to_time(today()), date_to_time(date));
    return lround(seconds / 86400.0);
}

string safe_name(const string& text) {
    string result;
    for (char c : text)
        if (string("/\\:*?\"<>|,").find(c) == string::npos) result += c;
    return trim(result);
}

void make_folders() {
    const char* subfolders[] = {"/notes", "/syllabus", "/inbox", "/inbox/done"};
    for (auto subfolder : subfolders) fs::create_directories(vault_folder + subfolder);
}

void load_settings() {
    settings["model"] = "llama3.2:1b";
    settings["port"] = "8080";
    settings["top_notes"] = "3";
    settings["behind_points"] = "15";
    settings["stale_days"] = "7";
    ifstream file(vault_folder + "/settings.txt");
    string line;
    while (getline(file, line)) {
        size_t equals = line.find('=');
        if (equals == string::npos || line[0] == '#') continue;
        settings[trim(line.substr(0, equals))] = trim(line.substr(equals + 1));
    }
}

void write_default_settings() {
    if (fs::exists(vault_folder + "/settings.txt")) return;
    ofstream file(vault_folder + "/settings.txt");
    file << "model=llama3.2:1b\nport=8080\ntop_notes=3\nbehind_points=15\nstale_days=7\n";
}

int setting_number(const string& name) {
    try { return stoi(settings[name]); } catch (...) { return 0; }
}

string deadline_key(const deadline& item) {
    return item.date + "|" + item.course + "|" + item.title;
}

void save_deadlines() {
    ofstream file(vault_folder + "/deadlines.csv");
    file << "date,course,title,done\n";
    for (auto& item : deadlines)
        file << item.date << "," << item.course << "," << item.title << "," << (item.done ? 1 : 0) << "\n";
}

void load_deadlines() {
    deadlines.clear();
    ifstream file(vault_folder + "/deadlines.csv");
    string line;
    getline(file, line);
    while (getline(file, line)) {
        auto parts = split_csv(trim(line));
        if (parts.size() < 3) continue;
        deadlines.push_back({parts[0], parts[1], parts[2], parts.size() > 3 && parts[3] == "1"});
    }
}

void save_study_log() {
    ofstream file(vault_folder + "/study_log.csv");
    file << "date,course\n";
    for (auto& entry : study_log) file << entry.first << "," << entry.second << "\n";
}

void load_study_log() {
    study_log.clear();
    ifstream file(vault_folder + "/study_log.csv");
    string line;
    getline(file, line);
    while (getline(file, line)) {
        auto parts = split_csv(trim(line));
        if (parts.size() >= 2) study_log.push_back({parts[0], parts[1]});
    }
}

void log_study(const string& course) {
    for (auto& entry : study_log)
        if (entry.first == today() && entry.second == course) return;
    study_log.push_back({today(), course});
    save_study_log();
}

string shift_date(const string& date, int days) {
    time_t moved = date_to_time(date) + (time_t)days * 86400;
    tm* parts = localtime(&moved);
    char buffer[16];
    strftime(buffer, sizeof buffer, "%Y-%m-%d", parts);
    return buffer;
}

void save_syllabus(const string& course) {
    ofstream file(vault_folder + "/syllabus/" + course + ".txt");
    for (auto& item : syllabus[course])
        file << item.name << "," << (item.done ? 1 : 0) << "," << item.date << "\n";
}

void load_syllabus() {
    syllabus.clear();
    for (auto& entry : fs::directory_iterator(vault_folder + "/syllabus")) {
        if (entry.path().extension() != ".txt") continue;
        string course = entry.path().stem().string();
        ifstream file(entry.path());
        string line;
        while (getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto parts = split_csv(line);
            if (parts.size() >= 2 && (parts[1] == "0" || parts[1] == "1"))
                syllabus[course].push_back({trim(parts[0]), parts[1] == "1", parts.size() > 2 ? trim(parts[2]) : ""});
            else
                syllabus[course].push_back({without_commas(line), false, ""});
        }
    }
}

void add_block(const string& course, int& number, string& block) {
    if (!trim(block).empty()) paragraphs.push_back({course, ++number, trim(block)});
    block.clear();
}

void load_notes() {
    paragraphs.clear();
    for (auto& entry : fs::directory_iterator(vault_folder + "/notes")) {
        if (entry.path().extension() != ".txt") continue;
        string course = entry.path().stem().string();
        ifstream file(entry.path());
        string line, block;
        int number = 0;
        while (getline(file, line)) {
            if (trim(line).empty()) add_block(course, number, block);
            else block += trim(line) + " ";
        }
        add_block(course, number, block);
    }
}

void save_quiz_scores() {
    ofstream file(vault_folder + "/quiz_scores.csv");
    file << "key,wrong,right\n";
    hash_set<string> written;
    for (auto& key : wrong_counts.keys()) {
        written.insert(key);
        file << key << "," << wrong_counts[key] << "," << (right_counts.has(key) ? right_counts[key] : 0) << "\n";
    }
    for (auto& key : right_counts.keys())
        if (written.insert(key)) file << key << ",0," << right_counts[key] << "\n";
}

void load_quiz_scores() {
    wrong_counts.clear();
    right_counts.clear();
    ifstream file(vault_folder + "/quiz_scores.csv");
    string line;
    getline(file, line);
    while (getline(file, line)) {
        auto parts = split_csv(trim(line));
        if (parts.size() < 3) continue;
        try {
            wrong_counts[parts[0]] = stoi(parts[1]);
            right_counts[parts[0]] = stoi(parts[2]);
        } catch (...) {}
    }
}
