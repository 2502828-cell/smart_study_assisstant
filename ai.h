#pragma once
#include "httplib.h"
#include "json.hpp"
#include "storage.h"
#include "search.h"
using json = nlohmann::json;

string call_ollama(const string& prompt) {
    json request = {{"model", settings["model"]}, {"prompt", prompt}, {"stream", false}, {"options", {{"num_predict", 200}}}};
    httplib::Client client("127.0.0.1", 11434);
    client.set_connection_timeout(3, 0);
    client.set_read_timeout(120, 0);
    auto response = client.Post("/api/generate", request.dump(-1, ' ', false, json::error_handler_t::replace), "application/json");
    if (!response || response->status != 200) return "";
    try { return json::parse(response->body).at("response").get<string>(); }
    catch (...) { return ""; }
}

bool ollama_is_running() {
    httplib::Client client("127.0.0.1", 11434);
    client.set_connection_timeout(0, 300000);
    client.set_read_timeout(1, 0);
    return (bool)client.Get("/");
}

string explain_from_notes(const dynamic_array<search_hit>& hits, const string& question) {
    string prompt = "Using ONLY the notes below, explain the answer to the question in simple words in at most 3 sentences.\n\nNotes:\n";
    int number = 1;
    for (auto& hit : hits) prompt += "[" + to_string(number++) + "] " + paragraphs[hit.paragraph_id].text.substr(0, 800) + "\n";
    prompt += "\nQuestion: " + question + "\nAnswer:";
    return call_ollama(prompt);
}

string answer_from_general_knowledge(const string& question) {
    return call_ollama("Answer briefly in at most 4 sentences. If you are not sure, say so.\n\nQuestion: " + question);
}
