#pragma once
#include "storage.h"
#include "deadlines.h"
#include "study.h"

struct plan_row {
    string course, title, date, status;
    int topics_left;
    long days_left;
    double pace;
};

int topics_left_in(const string& course) {
    auto* topics = topics_of(course);
    if (!topics) return 0;
    int left = 0;
    for (auto& item : *topics) if (!item.done) left++;
    return left;
}

string pace_text(const plan_row& row) {
    if (row.days_left <= 0) return to_string(row.topics_left) + " topics left and no time left";
    return to_string(row.topics_left) + " topics left, about " + format_decimal(row.pace, 1) + " per day";
}

dynamic_array<plan_row> study_plan() {
    dynamic_array<plan_row> rows;
    priority_heap<pair_of<double, int>> most_urgent;
    for (int position : pending_deadline_positions()) {
        deadline& item = deadlines[position];
        string course = find_course(item.course);
        if (course.empty() || !topics_of(course)) continue;
        int left = topics_left_in(course);
        if (left == 0) continue;
        long days = -days_since(item.date);
        double pace = days <= 0 ? 1000.0 : (double)left / days;
        string status = (days <= 0 || pace >= 1.0) ? "urgent" : (pace >= 0.5 ? "watch" : "ontrack");
        most_urgent.push(make_pair_of(pace, (int)rows.size()));
        rows.push_back({course, item.title, item.date, status, left, days, pace});
    }
    dynamic_array<plan_row> ordered;
    while (!most_urgent.empty()) {
        ordered.push_back(rows[most_urgent.top().second]);
        most_urgent.pop();
    }
    return ordered;
}

dynamic_array<string> all_warnings() {
    dynamic_array<string> lines = warning_lines();
    for (auto& row : study_plan())
        if (row.status == "urgent")
            lines.push_back(row.course + ": " + pace_text(row) + " before " + row.title + " (" + days_left_text(row.date) + ").");
    return lines;
}
