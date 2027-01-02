.pragma library

// The AI assistants whose apps an owner can install, and which Ask hands a question
// to (src/assistants.h, AssistantSheet.qml). "package" is the app's package, as
// Packages lists it; "ask" the name of its setting in Prefs.
const list = [
    { key: "claude", name: "Claude", maker: "Anthropic", package: "claude-desktop", ask: "askClaude",
      picture: "images/assistants/claude.svg",
      about: "Answers questions and helps you write, think and plan. Needs a Claude account." },
    { key: "chatgpt", name: "ChatGPT", maker: "OpenAI", package: "chatgpt", ask: "askChatgpt",
      picture: "images/assistants/chatgpt.svg",
      about: "Answers questions and helps you write, think and plan. Needs a ChatGPT account." }
]

function find(key) {
    return list.find(one => one.key === key) ?? null
}

// What Ask in Inks can ask for the text that is chosen, the question before it.
const tasks = [
    { key: "formal", label: "More formal", question: "Make this text more formal. Keep its language." },
    { key: "shorter", label: "Shorter", question: "Make this text shorter. Keep its language." },
    { key: "simpler", label: "Simpler", question: "Make this text simpler to read. Keep its language." },
    { key: "spelling", label: "Fix spelling",
      question: "Correct the spelling and grammar of this text. Keep its language." },
    { key: "english", label: "Translate to English", question: "Translate this text into English." }
]
