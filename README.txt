SMART STUDY ASSISTANT - a study companion that runs on your laptop

Build (Windows, Visual Studio): open "Developer Command Prompt for VS" in this folder and run build_msvc.bat
Build (Windows, g++ from MSYS2): run build.bat
Build (Linux): g++ -std=c++17 main.cpp -o smart_study_assistant -pthread

Run: smart_study_assistant
The browser opens at http://localhost:8080. Press Ctrl+C in the window to stop the program.
Always start it from this folder, so it can find the vault and web folders.

The AI is optional. Install Ollama and run: ollama pull llama3.2:1b
Everything else works without it.

Your data is plain text in the vault folder:
  vault/notes/Course.txt      your notes, blank line between paragraphs
  vault/syllabus/Course.txt   one topic per line
  vault/inbox/                drop files here, then press Import on the Notes page
  vault/settings.txt          model, port and warning limits

Deadlines: add them on the Deadlines page. Use the same course name as your syllabus and the study plan appears.

The pages are plain files in the web folder (layout.html, home.html, ask.html, notes.html, syllabus.html, quiz.html, deadlines.html, style.css).
Edit them, save, refresh the browser. No rebuild is needed.
Words in double curly brackets, like {{progress}}, are filled in by the program.

CODE_GUIDE.txt explains every feature and every file in plain words.
