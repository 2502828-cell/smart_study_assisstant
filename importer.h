#pragma once
#include "storage.h"
#include "search.h"
#include "deadlines.h"

string read_whole_file(const fs::path& path) {
    ifstream file(path);
    stringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

void move_to_done(const fs::path& path) {
    fs::path target = fs::path(vault_folder) / "inbox" / "done" / path.filename();
    fs::remove(target);
    fs::rename(path, target);
}

string import_inbox() {
    dynamic_array<string> names;
    for (auto& entry : fs::directory_iterator(vault_folder + "/inbox"))
        if (entry.is_regular_file()) names.push_back(entry.path().string());
    if (names.empty()) return "The inbox is empty. Put files in vault/inbox first.";
    sort(names.begin(), names.end());

    linked_queue<string> waiting;
    for (auto& name : names) waiting.enqueue(name);

    string report;
    bool notes_changed = false, deadlines_changed = false;
    while (!waiting.empty()) {
        fs::path path(waiting.dequeue());
        string extension = to_lower(path.extension().string());
        string stem = path.stem().string();
        string file_name = path.filename().string();

        if (extension == ".txt" && stem.size() > 9 && stem.substr(stem.size() - 9) == "_syllabus") {
            string course = safe_name(stem.substr(0, stem.size() - 9));
            hash_set<string> known_topics;
            for (auto& item : syllabus[course]) known_topics.insert(item.name);
            istringstream lines(read_whole_file(path));
            string line;
            int added = 0;
            while (getline(lines, line)) {
                string name = without_commas(line);
                if (name.empty() || !known_topics.insert(name)) continue;
                syllabus[course].push_back({name, false, ""});
                added++;
            }
            save_syllabus(course);
            report += file_name + ": syllabus for " + course + " (" + to_string(added) + " new topics)\n";
            move_to_done(path);
        } else if (extension == ".txt") {
            string course = safe_name(stem);
            ofstream notes_file(vault_folder + "/notes/" + course + ".txt", ios::app);
            notes_file << "\n\n" << read_whole_file(path) << "\n";
            notes_file.close();
            notes_changed = true;
            report += file_name + ": added to the notes of " + course + "\n";
            move_to_done(path);
        } else if (extension == ".csv") {
            istringstream lines(read_whole_file(path));
            string header, line;
            getline(lines, header);
            if (to_lower(trim(header)) != "date,course,title,done") {
                report += file_name + ": not recognised. A deadlines file must start with date,course,title,done\n";
                continue;
            }
            hash_set<string> known;
            for (auto& item : deadlines) known.insert(deadline_key(item));
            int added = 0;
            while (getline(lines, line)) {
                auto parts = split_csv(trim(line));
                if (parts.size() < 3 || !valid_date(trim(parts[0]))) continue;
                deadline item{trim(parts[0]), without_commas(parts[1]), without_commas(parts[2]), parts.size() > 3 && trim(parts[3]) == "1"};
                if (known.insert(deadline_key(item))) { deadlines.push_back(item); added++; }
            }
            save_deadlines();
            deadlines_changed = true;
            report += file_name + ": " + to_string(added) + " new deadlines\n";
            move_to_done(path);
        } else {
            report += file_name + ": not recognised (use .txt or .csv)\n";
        }
    }
    if (notes_changed) { load_notes(); build_word_index(); }
    if (deadlines_changed) rebuild_deadline_heap();
    return report;
}
