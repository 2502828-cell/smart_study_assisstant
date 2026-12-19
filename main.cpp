#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#endif
#include "httplib.h"
#include "json.hpp"
#include "storage.h"
#include "search.h"
#include "study.h"
#include "deadlines.h"
#include "quiz.h"
#include "planner.h"
#include "undo.h"
#include "ai.h"
#include "importer.h"
#include "server.h"

void load_everything() {
    make_folders();
    write_default_settings();
    load_settings();
    load_deadlines();
    load_study_log();
    load_syllabus();
    load_notes();
    load_quiz_scores();
    build_word_index();
    build_cards();
    rebuild_deadline_heap();
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    load_everything();
#ifdef _WIN32
    bool open_browser = !(argc > 1 && string(argv[1]) == "nobrowser");
    if (open_browser) system(("start http://localhost:" + settings["port"]).c_str());
#endif
    run_server();
    return 0;
}
