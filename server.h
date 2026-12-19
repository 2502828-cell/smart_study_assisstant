#pragma once
#include "httplib.h"
#include "storage.h"
#include "deadlines.h"
#include "study.h"
#include "planner.h"
#include "quiz.h"
#include "undo.h"
#include "ai.h"
#include "importer.h"

const string web_folder = "web";

string escape_html(const string& text) {
    string result;
    for (char c : text) {
        if (c == '&') result += "&amp;";
        else if (c == '<') result += "&lt;";
        else if (c == '>') result += "&gt;";
        else if (c == '"') result += "&quot;";
        else if (c == '\'') result += "&#39;";
        else result += c;
    }
    return result;
}

string with_line_breaks(const string& escaped) {
    string result;
    for (char c : escaped) result += (c == '\n') ? string("<br>") : string(1, c);
    return result;
}

string rich_text(const string& text) {
    string escaped = escape_html(text), result;
    size_t position = 0;
    while (true) {
        size_t fence = escaped.find("```", position);
        if (fence == string::npos) { result += with_line_breaks(escaped.substr(position)); break; }
        result += with_line_breaks(escaped.substr(position, fence - position));
        size_t line_end = escaped.find('\n', fence), closing = escaped.find("```", fence + 3);
        if (closing == string::npos || line_end == string::npos || line_end > closing) {
            result += with_line_breaks(escaped.substr(fence));
            break;
        }
        result += "<pre class=\"code\">" + escaped.substr(line_end + 1, closing - line_end - 1) + "</pre>";
        position = closing + 3;
    }
    return result;
}

string url_encode(const string& text) {
    string result;
    const char* hex = "0123456789ABCDEF";
    for (unsigned char c : text) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.') result += (char)c;
        else { result += '%'; result += hex[c >> 4]; result += hex[c & 15]; }
    }
    return result;
}

string highlight_matches(const string& text, hash_set<string>& question_stems) {
    string result, run;
    for (size_t i = 0; i <= text.size(); i++) {
        char c = i < text.size() ? text[i] : ' ';
        if (isalnum((unsigned char)c)) { run += c; continue; }
        if (!run.empty()) {
            string lower = to_lower(run);
            bool matches = !is_stop_word(lower) && question_stems.has(stem_word(lower));
            result += matches ? "<mark>" + escape_html(run) + "</mark>" : escape_html(run);
            run.clear();
        }
        if (i < text.size()) result += escape_html(string(1, c));
    }
    return result;
}

string read_file(const string& path) {
    ifstream file(path, ios::binary);
    stringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

string fill_template(const string& text, hash_map<string, string>& values) {
    string result;
    size_t position = 0;
    while (true) {
        size_t open = text.find("{{", position);
        size_t close = (open == string::npos) ? string::npos : text.find("}}", open);
        if (close == string::npos) { result += text.substr(position); break; }
        result += text.substr(position, open - position);
        string* value = values.find(text.substr(open + 2, close - open - 2));
        if (value) result += *value;
        position = close + 2;
    }
    return result;
}

string build_page(const string& key, const string& content) {
    string layout = read_file(web_folder + "/layout.html");
    if (layout.empty()) return "<h1>Cannot find web/layout.html</h1><p>Start the program from the SmartStudyAssistant folder.</p>";
    hash_map<string, string> values;
    values["status"] = ollama_is_running() ? "AI is online" : "AI is offline - your notes still work";
    size_t alerts = all_warnings().size();
    values["alert_badge"] = alerts > 0 ? "<span class=\"badge\">" + to_string(alerts) + "</span>" : "";
    values["page_class"] = "page-" + key;
    values["content"] = content;
    return fill_template(layout, values);
}

string show_file(const string& key, const string& file_name, hash_map<string, string>& values) {
    string html = read_file(web_folder + "/" + file_name);
    if (html.empty()) return build_page(key, "<p>Cannot find web/" + file_name + "</p>");
    return build_page(key, fill_template(html, values));
}

string undo_form() {
    return "<form method=\"post\" action=\"/undo\"><button class=\"plain\">Undo last action</button></form>";
}

string result_page(const string& key, const string& label, const string& content, bool with_undo = false) {
    string address = (key == "home") ? "/" : "/" + key;
    string html = "<div class=\"narrow\"><section>" + content;
    if (with_undo) html += undo_form();
    html += "<p><a href=\"" + address + "\">&larr; Back to " + label + "</a></p></section></div>";
    return build_page(key, html);
}

void send_html(httplib::Response& response, const string& html) {
    response.set_content(html, "text/html; charset=utf-8");
}

string question_html(const string& text) { return "<p class=\"question\">" + escape_html(text) + "</p>"; }
string answer_html(const string& text) { return "<div class=\"answer\">" + rich_text(text) + "</div>"; }

string warnings_html() {
    dynamic_array<string> lines = all_warnings();
    if (lines.empty()) return "<p class=\"quiet\">Nothing needs attention.</p>";
    string html;
    for (auto& line : lines) html += "<p class=\"warning\"><b>!</b> " + escape_html(line) + "</p>";
    return html;
}

string progress_html() {
    dynamic_array<string> courses = courses_with_syllabus();
    if (courses.empty()) return "<p class=\"quiet\">No syllabus yet. Add one on the Notes page.</p>";
    double total = 0;
    for (auto& course : courses) total += percent_done(course);
    string html;
    for (auto& course : courses) {
        double percent = percent_done(course);
        bool behind = courses.size() > 1 && ((total - percent) / (courses.size() - 1) - percent) > setting_number("behind_points");
        html += "<div class=\"row\"><span>" + escape_html(course) + "</span><b>" + format_decimal(percent, 0) + "%</b></div>"
                "<div class=\"bar\"><i class=\"" + string(behind ? "late" : "") + "\" style=\"width:" + format_decimal(percent, 0) + "%\"></i></div>";
    }
    return html;
}

string courses_html() {
    hash_map<string, int> counts;
    for (auto& item : paragraphs) counts[item.course]++;
    dynamic_array<string> names = counts.keys();
    sort(names.begin(), names.end());
    if (names.empty()) return "<p class=\"quiet\">No notes yet.</p>";
    string html;
    for (auto& name : names)
        html += "<p><a href=\"/notes/read?course=" + url_encode(name) + "\">" + escape_html(name) + "</a> - " + to_string(counts[name]) + " paragraphs</p>";
    return html;
}

string topics_html() {
    dynamic_array<string> courses = courses_with_syllabus();
    if (courses.empty()) return "<p class=\"quiet\">No syllabus yet. Add a file named Course_syllabus.txt to vault/inbox and import it on the Notes page.</p>";
    string html;
    for (auto& course : courses) {
        html += "<details open><summary>" + escape_html(course) + " - " + format_decimal(percent_done(course), 0) + "% done</summary>";
        auto* topics = topics_of(course);
        for (size_t i = 0; i < topics->size(); i++) {
            topic& item = (*topics)[i];
            if (item.done) {
                html += "<div class=\"topic-row\"><span class=\"finished\">" + escape_html(item.name) + "</span><span class=\"quiet\">" + item.date + "</span></div>";
            } else {
                string tag = topic_has_notes(course, item.name) ? "" : " <span class=\"tag\">no notes yet</span>";
                html += "<div class=\"topic-row\"><span>" + escape_html(item.name) + tag + "</span><form method=\"post\" action=\"/topic\">"
                        "<input type=\"hidden\" name=\"course\" value=\"" + escape_html(course) + "\">"
                        "<input type=\"hidden\" name=\"position\" value=\"" + to_string(i) + "\"><button class=\"small\">Done</button></form></div>";
            }
        }
        html += "</details>";
    }
    return html;
}

string deadlines_html() {
    dynamic_array<int> positions = pending_deadline_positions();
    if (positions.empty()) return "<p class=\"quiet\">No pending deadlines.</p>";
    string html;
    for (int position : positions) {
        deadline& item = deadlines[position];
        html += "<div class=\"topic-row\"><span>" + escape_html(item.date + "  " + item.course + " - " + item.title) +
                " <span class=\"quiet\">(" + days_left_text(item.date) + ")</span></span>"
                "<form method=\"post\" action=\"/deadline/done\"><input type=\"hidden\" name=\"position\" value=\"" + to_string(position) +
                "\"><button class=\"small\">Done</button></form></div>";
    }
    return html;
}

string notes_html(const dynamic_array<search_hit>& hits, const string& question) {
    hash_set<string> question_stems;
    for (auto& word : split_words(question)) question_stems.insert(stem_word(word));
    string html;
    for (auto& hit : hits) {
        paragraph& item = paragraphs[hit.paragraph_id];
        html += "<div class=\"note\"><p class=\"source\">" + escape_html(item.course) + " - paragraph " + to_string(item.number) +
                "</p><p>" + highlight_matches(item.text, question_stems) + "</p></div>";
    }
    return html;
}

string plan_html() {
    dynamic_array<plan_row> rows = study_plan();
    if (rows.empty()) return "<p class=\"quiet\">Add a deadline for a course that has a syllabus and your study plan appears here.</p>";
    string html;
    for (auto& row : rows) {
        string label = row.status == "urgent" ? "Urgent" : (row.status == "watch" ? "Keep an eye on it" : "On track");
        html += "<div class=\"plan plan-" + row.status + "\"><b>" + escape_html(row.course) + "</b> - " + escape_html(row.title) +
                " <span class=\"quiet\">(" + days_left_text(row.date) + ")</span><br>" + escape_html(pace_text(row)) +
                " <span class=\"label\">" + label + "</span></div>";
    }
    return html;
}

string weak_spots_html() {
    dynamic_array<int> positions = weak_card_positions(5);
    if (positions.empty()) return "<p class=\"quiet\">Nothing yet. Questions you miss will be listed here.</p>";
    string html;
    for (int position : positions) {
        card& item = cards[position];
        html += "<div class=\"topic-row\"><span>" + escape_html(item.blanked) + "</span><span class=\"quiet\">answer: " + escape_html(item.answer) +
                " - missed " + to_string(times_wrong(item.key)) + "x</span></div>";
    }
    return html;
}

string streak_text() {
    int streak = study_streak();
    if (streak == 0) return "No study streak yet. Study something today to start one.";
    return "Study streak: " + to_string(streak) + (streak == 1 ? " day" : " days") + " in a row.";
}

string general_question_form(const string& question, const string& label) {
    return "<form method=\"post\" action=\"/general\"><input type=\"hidden\" name=\"q\" value=\"" + escape_html(question) +
           "\"><button class=\"plain\">" + label + "</button></form>";
}

string topic_picker_html(const string& course, int suggested) {
    auto* topics = topics_of(course);
    if (!topics) return "";
    string html = "<h3>Which syllabus topic did this cover?</h3><form method=\"post\" action=\"/paragraph/confirm\">"
                  "<input type=\"hidden\" name=\"course\" value=\"" + escape_html(course) + "\"><select name=\"topic\">";
    for (size_t i = 0; i < topics->size(); i++) {
        if ((*topics)[i].done) continue;
        html += "<option value=\"" + to_string(i) + "\"" + ((int)i == suggested ? " selected" : "") + ">" + escape_html((*topics)[i].name) + "</option>";
    }
    return html + "<option value=\"-1\">None of these</option></select><button>Mark done</button></form>";
}

string quiz_course_picker(const string& selected) {
    string html = "<form method=\"get\" action=\"/quiz\" class=\"inline\"><select name=\"course\"><option value=\"\">All courses</option>";
    hash_set<string> seen;
    for (auto& item : cards)
        if (seen.insert(item.course))
            html += "<option value=\"" + escape_html(item.course) + "\"" + (item.course == selected ? " selected" : "") + ">" + escape_html(item.course) + "</option>";
    return html + "</select><button class=\"small\">Practise</button></form>";
}

string quiz_question_html(const string& course) {
    if (cards.empty()) return "<p class=\"quiet\">" + escape_html(quiz_summary()) + "</p>";
    int position = pick_card(course);
    if (position < 0) return "<p class=\"quiet\">No questions for that course yet.</p>";
    card& item = cards[position];
    return "<p class=\"quiz-sentence\">" + escape_html(item.blanked) + "</p>"
           "<p class=\"quiet\">From " + escape_html(item.course) + ", paragraph " + to_string(item.paragraph_number) + "</p>"
           "<form method=\"post\" action=\"/quiz/answer\"><input type=\"hidden\" name=\"key\" value=\"" + escape_html(item.key) + "\">"
           "<input type=\"hidden\" name=\"course\" value=\"" + escape_html(course) + "\">"
           "<input name=\"answer\" placeholder=\"Fill in the blank\" autofocus autocomplete=\"off\">"
           "<button name=\"action\" value=\"check\">Check</button><button class=\"plain\" name=\"action\" value=\"show\">Show answer</button></form>";
}

void run_server() {
    httplib::Server server;

    server.Get("/", [](const httplib::Request&, httplib::Response& response) {
        hash_map<string, string> values;
        values["study_next"] = escape_html(study_next_advice());
        values["warnings"] = warnings_html();
        values["next_deadline"] = escape_html(next_deadline_text());
        values["progress"] = progress_html();
        values["quiz_summary"] = escape_html(quiz_summary());
        values["streak"] = escape_html(streak_text());
        values["accuracy"] = escape_html(quiz_accuracy_text());
        send_html(response, show_file("home", "home.html", values));
    });

    server.Get("/ask", [](const httplib::Request&, httplib::Response& response) {
        hash_map<string, string> values;
        send_html(response, show_file("ask", "ask.html", values));
    });

    server.Get("/notes", [](const httplib::Request&, httplib::Response& response) {
        hash_map<string, string> values;
        values["courses"] = courses_html();
        send_html(response, show_file("notes", "notes.html", values));
    });

    server.Get("/syllabus", [](const httplib::Request&, httplib::Response& response) {
        hash_map<string, string> values;
        values["topics"] = topics_html();
        values["warnings"] = warnings_html();
        send_html(response, show_file("syllabus", "syllabus.html", values));
    });

    server.Get("/quiz", [](const httplib::Request& request, httplib::Response& response) {
        string course = request.get_param_value("course");
        hash_map<string, string> values;
        values["course_picker"] = quiz_course_picker(course);
        values["question"] = quiz_question_html(course);
        values["weak_spots"] = weak_spots_html();
        values["accuracy"] = escape_html(quiz_accuracy_text());
        send_html(response, show_file("quiz", "quiz.html", values));
    });

    server.Get("/deadlines", [](const httplib::Request&, httplib::Response& response) {
        hash_map<string, string> values;
        values["deadline_list"] = deadlines_html();
        values["plan"] = plan_html();
        send_html(response, show_file("deadlines", "deadlines.html", values));
    });

    server.Get("/notes/read", [](const httplib::Request& request, httplib::Response& response) {
        string course = find_course(request.get_param_value("course"));
        if (course.empty()) { response.set_redirect("/notes"); return; }
        string html = "<h2>" + escape_html(course) + "</h2>";
        for (auto& item : paragraphs)
            if (item.course == course)
                html += "<div class=\"note\"><p class=\"source\">paragraph " + to_string(item.number) + "</p><p>" + escape_html(item.text) + "</p></div>";
        send_html(response, result_page("notes", "Notes", html));
    });

    server.Get("/style.css", [](const httplib::Request&, httplib::Response& response) {
        response.set_content(read_file(web_folder + "/style.css"), "text/css; charset=utf-8");
    });

    server.Post("/ask", [](const httplib::Request& request, httplib::Response& response) {
        string question = trim(request.get_param_value("q"));
        dynamic_array<search_hit> hits = search_notes(question, setting_number("top_notes"));
        string html = question_html(question);
        if (hits.empty()) {
            html += answer_html("Nothing in your notes matches this question.") +
                    general_question_form(question, "Ask the AI from its own knowledge");
        } else {
            html += "<h3>From your notes</h3>" + notes_html(hits, question);
            string explanation = explain_from_notes(hits, question);
            if (!explanation.empty()) html += "<h3>In simple words (AI)</h3>" + answer_html(explanation);
            else if (ollama_is_running()) html += "<p class=\"quiet\">The AI did not answer. Check that the model named in vault/settings.txt is downloaded.</p>";
            else html += "<p class=\"quiet\">The AI is off, so only your notes are shown.</p>";
            html += general_question_form(question, "Not what you wanted? Ask the AI from its own knowledge");
        }
        send_html(response, result_page("ask", "Ask", html));
    });

    server.Post("/general", [](const httplib::Request& request, httplib::Response& response) {
        string question = trim(request.get_param_value("q"));
        string reply = answer_from_general_knowledge(question);
        string text = reply.empty() ? "The AI is not available right now." : "From the AI's general knowledge, not from your notes. It may be wrong.\n\n" + trim(reply);
        send_html(response, result_page("ask", "Ask", question_html(question) + answer_html(text)));
    });

    server.Post("/paragraph", [](const httplib::Request& request, httplib::Response& response) {
        string typed = trim(request.get_param_value("course"));
        string course = find_course(typed);
        if (course.empty()) course = safe_name(typed);
        string text = trim(request.get_param_value("text"));
        if (course.empty() || text.empty()) {
            send_html(response, result_page("notes", "Notes", answer_html("A course name and some notes are needed.")));
            return;
        }
        save_paragraph(course, text);
        build_cards();
        send_html(response, result_page("notes", "Notes", answer_html("Saved to " + course + ".") + topic_picker_html(course, suggest_topic(course, text))));
    });

    server.Post("/paragraph/confirm", [](const httplib::Request& request, httplib::Response& response) {
        string course = request.get_param_value("course");
        int position = -1;
        try { position = stoi(request.get_param_value("topic")); } catch (...) {}
        string message = position < 0 ? "No topic marked." : mark_topic(course, position);
        send_html(response, result_page("notes", "Notes", answer_html(message), position >= 0));
    });

    server.Post("/upload", [](const httplib::Request& request, httplib::Response& response) {
        if (!request.form.has_file("file")) {
            send_html(response, result_page("notes", "Notes", answer_html("Choose a file first.")));
            return;
        }
        httplib::FormData file = request.form.get_file("file");
        string kind = request.form.get_field("kind");
        string stem = fs::path(file.filename).stem().string();
        if (stem.size() > 9 && stem.substr(stem.size() - 9) == "_syllabus") stem = stem.substr(0, stem.size() - 9);
        string course = safe_name(trim(request.form.get_field("course")));
        if (course.empty()) course = safe_name(stem);
        while (!course.empty() && course[0] == '.') course.erase(0, 1);
        if (kind != "deadlines" && course.empty()) {
            send_html(response, result_page("notes", "Notes", answer_html("Please type a course name for this file.")));
            return;
        }
        string content = file.content;
        if (content.compare(0, 3, "\xEF\xBB\xBF") == 0) content = content.substr(3);
        string target = kind == "notes" ? course + ".txt" : (kind == "syllabus" ? course + "_syllabus.txt" : "deadlines_upload.csv");
        ofstream saved(vault_folder + "/inbox/" + target, ios::binary);
        saved << content;
        saved.close();
        string report = import_inbox();
        build_cards();
        send_html(response, result_page("notes", "Notes", "<div class=\"answer\">" + with_line_breaks(escape_html(report)) + "</div>"));
    });

    server.Post("/import", [](const httplib::Request&, httplib::Response& response) {
        string report = import_inbox();
        build_cards();
        send_html(response, result_page("notes", "Notes", "<div class=\"answer\">" + with_line_breaks(escape_html(report)) + "</div>"));
    });

    server.Post("/topic", [](const httplib::Request& request, httplib::Response& response) {
        int position = -1;
        try { position = stoi(request.get_param_value("position")); } catch (...) {}
        mark_topic(request.get_param_value("course"), position);
        response.set_redirect("/syllabus");
    });

    server.Post("/deadline", [](const httplib::Request& request, httplib::Response& response) {
        string message = add_deadline(trim(request.get_param_value("date")), request.get_param_value("course"), request.get_param_value("title"));
        send_html(response, result_page("deadlines", "Deadlines", answer_html(message), true));
    });

    server.Post("/deadline/done", [](const httplib::Request& request, httplib::Response& response) {
        int position = -1;
        try { position = stoi(request.get_param_value("position")); } catch (...) {}
        mark_deadline_done(position);
        response.set_redirect("/deadlines");
    });

    server.Post("/undo", [](const httplib::Request&, httplib::Response& response) {
        send_html(response, result_page("home", "Today", answer_html(undo_last_action())));
    });

    server.Post("/quiz/answer", [](const httplib::Request& request, httplib::Response& response) {
        string course = request.get_param_value("course");
        int* found = card_position.find(request.get_param_value("key"));
        if (!found) { response.set_redirect("/quiz"); return; }
        card& item = cards[*found];
        bool correct = request.get_param_value("action") == "check" && answer_is_correct(request.get_param_value("answer"), item.answer);
        record_answer(*found, correct);
        string html = correct ? "<div class=\"answer good\">Correct!</div>" : "<div class=\"answer bad\">Not quite. The answer is: <b>" + escape_html(item.answer) + "</b></div>";
        html += "<p>" + escape_html(item.sentence) + "</p><p class=\"quiet\">From " + escape_html(item.course) + ", paragraph " + to_string(item.paragraph_number) + "</p>"
                "<form method=\"get\" action=\"/quiz\"><input type=\"hidden\" name=\"course\" value=\"" + escape_html(course) + "\"><button>Next question</button></form>";
        send_html(response, result_page("quiz", "Quiz", html));
    });

    int port = setting_number("port");
    cout << "Smart Study Assistant is running at http://localhost:" << port << "\nPress Ctrl+C in this window to stop it." << endl;
    if (!server.listen("127.0.0.1", port))
        cout << "Could not start. Is port " << port << " already in use? Change it in vault/settings.txt." << endl;
}
