#pragma once
#include "storage.h"

priority_heap<pair_of<string, int>> deadline_heap(true);

void rebuild_deadline_heap() {
    deadline_heap.clear();
    for (size_t i = 0; i < deadlines.size(); i++)
        if (!deadlines[i].done) deadline_heap.push(make_pair_of(deadlines[i].date, (int)i));
}

string days_left_text(const string& date) {
    long left = -days_since(date);
    if (left == 0) return "due today";
    if (left > 0) return to_string(left) + (left == 1 ? " day left" : " days left");
    return to_string(-left) + (left == -1 ? " day overdue" : " days overdue");
}

string add_deadline(const string& date, const string& course, const string& title) {
    if (!valid_date(date)) return "The date must look like 2026-12-20.";
    if (without_commas(course).empty() || without_commas(title).empty()) return "Course and title are needed.";
    deadline item{date, without_commas(course), without_commas(title), false};
    deadlines.push_back(item);
    save_deadlines();
    rebuild_deadline_heap();
    undo_stack.push({"deadline_added", deadline_key(item)});
    return "Added: " + item.course + " - " + item.title + " on " + item.date + " (" + days_left_text(item.date) + ").";
}

dynamic_array<int> pending_deadline_positions() {
    dynamic_array<int> positions;
    auto copy = deadline_heap;
    while (!copy.empty()) {
        positions.push_back(copy.top().second);
        copy.pop();
    }
    return positions;
}

string next_deadline_text() {
    if (deadline_heap.empty()) return "No deadlines yet.";
    deadline& item = deadlines[deadline_heap.top().second];
    return item.course + " - " + item.title + " on " + item.date + " (" + days_left_text(item.date) + ")";
}

string mark_deadline_done(int position) {
    if (position < 0 || position >= (int)deadlines.size() || deadlines[position].done) return "No such deadline.";
    deadlines[position].done = true;
    undo_stack.push({"deadline_done", deadline_key(deadlines[position])});
    string title = deadlines[position].course + " - " + deadlines[position].title;
    save_deadlines();
    rebuild_deadline_heap();
    return "Marked done: " + title;
}
