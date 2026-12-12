.pragma library

// The functions behind the fx button in Cells: twenty of the most used ones in
// Excel. Each field of a function is filled in in a window of its own.
//
// Field types: "range" cells to mark, "value" a cell or something typed,
// "number" a whole number, "condition" two values and how they compare,
// "criteria" how the tested cells compare with a value, "match" how VLOOKUP looks.
function cellsOf(label) { return [{ key: "cells", label: label, type: "range" }] }
function textOf() { return [{ key: "text", label: "Text", type: "value" }] }
function letters() {
    return textOf().concat([{ key: "count", label: "How many letters", type: "number", start: 1 }])
}
function tests() {
    return [{ key: "first", label: "First test", type: "condition" },
            { key: "second", label: "Second test", type: "condition" }]
}

const list = [
    { name: "SUM", help: "Add up numbers", fields: cellsOf("Cells to add") },
    { name: "AVERAGE", help: "The average", fields: cellsOf("Cells") },
    { name: "COUNT", help: "How many numbers", fields: cellsOf("Cells") },
    { name: "COUNTA", help: "How many filled", fields: cellsOf("Cells") },
    { name: "MIN", help: "The smallest", fields: cellsOf("Cells") },
    { name: "MAX", help: "The largest", fields: cellsOf("Cells") },
    { name: "IF", help: "This or that", fields: [
        { key: "test", label: "If", type: "condition" },
        { key: "then", label: "Then show", type: "value" },
        { key: "otherwise", label: "Otherwise show", type: "value", optional: true }] },
    { name: "IFERROR", help: "Instead of an error", fields: [
        { key: "value", label: "Try this", type: "value" },
        { key: "otherwise", label: "If it fails, show", type: "value" }] },
    { name: "SUMIF", help: "Add what matches", fields: [
        { key: "cells", label: "Cells to test", type: "range" },
        { key: "match", label: "Must be", type: "criteria" },
        { key: "added", label: "Cells to add", type: "range", optional: true }] },
    { name: "COUNTIF", help: "Count what matches", fields: [
        { key: "cells", label: "Cells to test", type: "range" },
        { key: "match", label: "Must be", type: "criteria" }] },
    { name: "VLOOKUP", help: "Find in a table", fields: [
        { key: "wanted", label: "Look for", type: "value" },
        { key: "table", label: "In the table", type: "range" },
        { key: "column", label: "Give back column", type: "number", start: 2 },
        { key: "exact", label: "Match", type: "match", start: "exact" }] },
    { name: "ROUND", help: "Fewer decimals", fields: [
        { key: "value", label: "Number", type: "value" },
        { key: "places", label: "Decimals", type: "number", start: 0 }] },
    { name: "AND", help: "Both are true", fields: tests() },
    { name: "OR", help: "One is true", fields: tests() },
    { name: "CONCAT", help: "Join texts", fields: [
        { key: "first", label: "First", type: "value" },
        { key: "second", label: "Second", type: "value" },
        { key: "third", label: "Third", type: "value", optional: true }] },
    { name: "LEFT", help: "First letters", fields: letters() },
    { name: "RIGHT", help: "Last letters", fields: letters() },
    { name: "LEN", help: "Length of a text", fields: textOf() },
    { name: "TRIM", help: "Remove extra spaces", fields: textOf() },
    { name: "TODAY", help: "Today's date", fields: [] }
]

const reference = /^[A-Za-z]{1,2}\d{1,5}(:[A-Za-z]{1,2}\d{1,5})?$/
const numeric = /^-?\d+([.,]\d+)?$/

// What was typed or marked, as it is written in a formula.
function written(text) {
    const t = String(text ?? "").trim()
    if (t === "")
        return ""
    if (t.startsWith("="))
        return t.substring(1)
    if (reference.test(t) || /^(true|false)$/i.test(t))
        return t.toUpperCase()
    if (numeric.test(t))
        return t.replace(",", ".")
    return "\"" + t.replace(/"/g, "\"\"") + "\""
}

// The condition of SUMIF and COUNTIF, such as 5, ">5" or ">"&B1.
function criteria(op, text) {
    const t = String(text ?? "").trim()
    if (t === "")
        return ""
    if (op === "=")
        return written(t)
    if (reference.test(t))
        return "\"" + op + "\"&" + t.toUpperCase()
    const value = numeric.test(t) ? t.replace(",", ".") : t.replace(/"/g, "\"\"")
    return "\"" + op + value + "\""
}

// The formula for what has been filled in, or "" while something is missing.
function build(chosen, values) {
    const parts = []
    for (const field of chosen.fields) {
        const key = field.key
        const op = values[key + "Op"] ?? "="
        let part = ""
        if (field.type === "condition") {
            const left = written(values[key + "Left"])
            const right = written(values[key + "Right"])
            if (left !== "" && right !== "")
                part = left + op + right
        } else if (field.type === "criteria") {
            part = criteria(op, values[key + "Right"])
        } else if (field.type === "match") {
            part = values[key] === "about" ? "TRUE" : "FALSE"
        } else if (field.type === "number") {
            part = String(values[key] ?? field.start)
        } else {
            part = written(values[key])
        }
        if (part !== "")
            parts.push(part)
        else if (!field.optional)
            return ""
    }
    return "=" + chosen.name + "(" + parts.join(",") + ")"
}

// What the fields of a function hold before anything is filled in.
function start(chosen, above) {
    const values = {}
    for (const field of chosen.fields) {
        if (field.start !== undefined)
            values[field.key] = field.start
    }
    // For adding up and the like, the numbers above are the likely ones.
    if (above !== "" && chosen.fields.length === 1 && chosen.fields[0].type === "range")
        values[chosen.fields[0].key] = above
    return values
}
