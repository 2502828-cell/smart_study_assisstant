#pragma once
#include "storage.h"
#include "deadlines.h"
#include "study.h"

string undo_last_action() {
    if (undo_stack.empty()) return "Nothing to undo.";
    action last = undo_stack.top();
    undo_stack.pop();

    if (last.type == "deadline_added") {
        for (int i = (int)deadlines.size() - 1; i >= 0; i--)
            if (deadline_key(deadlines[i]) == last.key) {
                string title = deadlines[i].course + " - " + deadlines[i].title;
                deadlines.erase(i);
                save_deadlines();
                rebuild_deadline_heap();
                return "Undone: removed the deadline " + title + ".";
            }
    } else if (last.type == "deadline_done") {
        for (int i = (int)deadlines.size() - 1; i >= 0; i--)
            if (deadline_key(deadlines[i]) == last.key && deadlines[i].done) {
                deadlines[i].done = false;
                save_deadlines();
                rebuild_deadline_heap();
                return "Undone: " + deadlines[i].course + " - " + deadlines[i].title + " is pending again.";
            }
    } else if (last.type == "topic_done") {
        size_t bar = last.key.rfind('|');
        string course = last.key.substr(0, bar);
        int position = stoi(last.key.substr(bar + 1));
        auto* topics = topics_of(course);
        if (topics && position < (int)topics->size()) {
            (*topics)[position].done = false;
            (*topics)[position].date = "";
            save_syllabus(course);
            return "Undone: \"" + (*topics)[position].name + "\" is not done again.";
        }
    }
    return "Could not undo that action.";
}
