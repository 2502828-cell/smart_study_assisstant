#pragma once
#include "storage.h"
#include "search.h"

dynamic_array<string> all_courses() {
    hash_set<string> names;
    for (auto& course : syllabus.keys()) names.insert(course);
    for (auto& item : paragraphs) names.insert(item.course);
    dynamic_array<string> list = names.items();
    sort(list.begin(), list.end());
    return list;
}

string find_course(const string& typed) {
    for (auto& course : all_courses())
        if (to_lower(course) == to_lower(trim(typed))) return course;
    return "";
}

dynamic_array<topic>* topics_of(const string& course) {
    dynamic_array<topic>* topics = syllabus.find(course);
    return (topics == nullptr || topics->empty()) ? nullptr : topics;
}

dynamic_array<string> courses_with_syllabus() {
    dynamic_array<string> courses;
    for (auto& course : all_courses()) if (topics_of(course)) courses.push_back(course);
    return courses;
}

double percent_done(const string& course) {
    auto* topics = topics_of(course);
    if (!topics) return 0;
    int done = 0;
    for (auto& item : *topics) if (item.done) done++;
    return 100.0 * done / topics->size();
}

string next_topic_name(const string& course) {
    auto* topics = topics_of(course);
    if (!topics) return "";
    for (auto& item : *topics) if (!item.done) return item.name;
    return "";
}

string last_study_date(const string& course) {
    string latest;
    for (auto& entry : study_log)
        if (entry.second == course && entry.first > latest) latest = entry.first;
    return latest;
}

void save_paragraph(const string& course, const string& text) {
    ofstream file(vault_folder + "/notes/" + course + ".txt", ios::app);
    file << "\n\n" << text << "\n";
    file.close();
    load_notes();
    build_word_index();
    log_study(course);
}

int suggest_topic(const string& course, const string& text) {
    auto* topics = topics_of(course);
    if (!topics) return -1;
    hash_set<string> words_in_text;
    for (auto& word : split_words(text)) words_in_text.insert(stem_word(word));
    int best_position = -1, best_matches = 0;
    for (size_t i = 0; i < topics->size(); i++) {
        if ((*topics)[i].done) continue;
        int matches = 0;
        for (auto& word : split_words((*topics)[i].name))
            if (!is_stop_word(word) && words_in_text.has(stem_word(word))) matches++;
        if (matches > best_matches) { best_matches = matches; best_position = (int)i; }
    }
    return best_position;
}

string mark_topic(const string& course, int position) {
    auto* topics = topics_of(course);
    if (!topics || position < 0 || position >= (int)topics->size()) return "No such topic.";
    topic& chosen = (*topics)[position];
    if (chosen.done) return "That topic is already done.";
    chosen.done = true;
    chosen.date = today();
    save_syllabus(course);
    log_study(course);
    undo_stack.push({"topic_done", course + "|" + to_string(position)});
    return "Marked \"" + chosen.name + "\" as done. " + course + " is now " + format_decimal(percent_done(course), 0) + "% complete.";
}

bool topic_has_notes(const string& course, const string& topic_name) {
    for (auto& word : split_words(topic_name)) {
        if (is_stop_word(word)) continue;
        dynamic_array<int>* ids = word_index.find(stem_word(word));
        if (!ids) continue;
        for (int id : *ids)
            if (paragraphs[id].course == course) return true;
    }
    return false;
}

dynamic_array<string> topics_without_notes(const string& course) {
    dynamic_array<string> missing;
    auto* topics = topics_of(course);
    if (!topics) return missing;
    for (auto& item : *topics)
        if (!item.done && !topic_has_notes(course, item.name)) missing.push_back(item.name);
    return missing;
}

int study_streak() {
    hash_set<string> days_studied;
    for (auto& entry : study_log) days_studied.insert(entry.first);
    string day = today();
    if (!days_studied.has(day)) day = shift_date(day, -1);
    int streak = 0;
    while (days_studied.has(day)) {
        streak++;
        day = shift_date(day, -1);
    }
    return streak;
}

dynamic_array<string> warning_lines() {
    dynamic_array<string> lines;
    dynamic_array<string> courses = courses_with_syllabus();
    if (courses.size() >= 2) {
        double total = 0;
        for (auto& course : courses) total += percent_done(course);
        priority_heap<pair_of<double, string>> biggest_gaps;
        for (auto& course : courses) {
            double others_average = (total - percent_done(course)) / (courses.size() - 1);
            double gap = others_average - percent_done(course);
            if (gap > setting_number("behind_points")) biggest_gaps.push(make_pair_of(gap, course));
        }
        while (!biggest_gaps.empty()) {
            double gap = biggest_gaps.top().first;
            string course = biggest_gaps.top().second;
            biggest_gaps.pop();
            int topics_behind = (int)(gap / 100.0 * topics_of(course)->size() + 0.5);
            lines.push_back(course + " is " + format_decimal(gap, 0) + " points behind your other courses (about " +
                            to_string(topics_behind) + (topics_behind == 1 ? " topic" : " topics") + ").");
        }
    }
    for (auto& course : courses) {
        dynamic_array<string> missing = topics_without_notes(course);
        if (missing.empty()) continue;
        string names = missing[0];
        for (size_t i = 1; i < missing.size() && i < 3; i++) names += ", " + missing[i];
        if (missing.size() > 3) names += " and " + to_string(missing.size() - 3) + " more";
        lines.push_back(course + " has no notes yet for: " + names + ".");
    }
    for (auto& course : courses) {
        string last = last_study_date(course);
        if (!last.empty() && days_since(last) > setting_number("stale_days"))
            lines.push_back("You have not studied " + course + " for " + to_string(days_since(last)) + " days.");
    }
    return lines;
}

string study_next_advice() {
    dynamic_array<string> courses = courses_with_syllabus();
    if (courses.empty()) return "Add a syllabus on the Notes page and this box will tell you what to study next.";
    string lowest;
    for (auto& course : courses)
        if (percent_done(course) < 100 && (lowest.empty() || percent_done(course) < percent_done(lowest))) lowest = course;
    if (lowest.empty()) return "Every syllabus topic is done. Use the quiz to revise.";
    return "Study " + lowest + " next. Only " + format_decimal(percent_done(lowest), 0) + "% of its syllabus is done. Next topic: " + next_topic_name(lowest) + ".";
}
