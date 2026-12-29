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

// "B2" or "B2:D5" as the columns and rows it covers, {x, y, width, height} from
// the top left cell, or null.
function areaOf(name) {
    const found = /^([A-Z]+)(\d+)(?::([A-Z]+)(\d+))?$/.exec(String(name).toUpperCase())
    if (!found)
        return null
    const columnOf = letters => [...letters].reduce((sum, letter) => sum * 26 + letter.charCodeAt(0) - 64, 0) - 1
    const left = columnOf(found[1])
    const top = Number(found[2]) - 1
    const right = found[3] ? columnOf(found[3]) : left
    const bottom = found[4] ? Number(found[4]) - 1 : top
    return { x: Math.min(left, right), y: Math.min(top, bottom),
             width: Math.abs(right - left), height: Math.abs(bottom - top) }
}

// --- The other way: from a formula to the fields that made it ---

// The parts of text between commas that are not inside quotes or brackets.
function split(text) {
    const parts = []
    let depth = 0
    let quoted = false
    let from = 0
    for (let i = 0; i < text.length; ++i) {
        const c = text[i]
        if (c === "\"")
            quoted = !quoted
        else if (!quoted && c === "(")
            ++depth
        else if (!quoted && c === ")")
            --depth
        else if (!quoted && depth === 0 && c === ",") {
            parts.push(text.substring(from, i))
            from = i + 1
        }
    }
    parts.push(text.substring(from))
    return parts
}

// What stands in a field for a part of a formula: the opposite of written().
function unwritten(part) {
    const p = part.trim()
    if (p.length >= 2 && p[0] === "\"" && p[p.length - 1] === "\"" && !/[^"]"[^"]/.test(p.slice(1, -1)))
        return p.slice(1, -1).replace(/""/g, "\"")
    if (reference.test(p) || numeric.test(p) || /^(true|false)$/i.test(p))
        return p
    return "=" + p
}

// A comparison such as A1>3 split in its left side, how they compare and its right side.
function compared(part) {
    let quoted = false
    let depth = 0
    for (let i = 0; i < part.length; ++i) {
        const c = part[i]
        if (c === "\"") {
            quoted = !quoted
        } else if (!quoted && c === "(") {
            ++depth
        } else if (!quoted && c === ")") {
            --depth
        } else if (!quoted && depth === 0 && (c === "<" || c === ">" || c === "=")) {
            const two = part.substring(i, i + 2)
            const op = two === "<>" || two === "<=" || two === ">=" ? two : c
            return { left: part.substring(0, i), op: op, right: part.substring(i + op.length) }
        }
    }
    return null
}

// The function and the fields that a formula was made from, or null if it was
// typed in some other way than the fx window builds them: { entry, values }.
function parse(formula) {
    const match = /^=([A-Za-z]+)\((.*)\)$/.exec(String(formula ?? "").trim())
    if (!match)
        return null
    const entry = list.find(item => item.name === match[1].toUpperCase())
    if (!entry)
        return null
    const parts = entry.fields.length === 0 ? [] : split(match[2])
    if (parts.length > entry.fields.length || (entry.fields.length === 0 && match[2].trim() !== ""))
        return null
    const values = {}
    for (let i = 0; i < parts.length; ++i) {
        const field = entry.fields[i]
        const part = parts[i].trim()
        if (field.type === "condition") {
            const found = compared(part)
            if (!found)
                return null
            values[field.key + "Left"] = unwritten(found.left)
            values[field.key + "Op"] = found.op
            values[field.key + "Right"] = unwritten(found.right)
        } else if (field.type === "criteria") {
            const text = /^"(<>|<=|>=|<|>)"&(.+)$/.exec(part)
            const quoted = /^"(<>|<=|>=|<|>)(.*)"$/.exec(part)
            if (text) {
                values[field.key + "Op"] = text[1]
                values[field.key + "Right"] = text[2]
            } else if (quoted) {
                values[field.key + "Op"] = quoted[1]
                values[field.key + "Right"] = quoted[2].replace(/""/g, "\"")
            } else {
                values[field.key + "Op"] = "="
                values[field.key + "Right"] = unwritten(part)
            }
        } else if (field.type === "match") {
            values[field.key] = part.toUpperCase() === "TRUE" ? "about" : "exact"
        } else if (field.type === "number") {
            if (!/^\d+$/.test(part))
                return null
            values[field.key] = Number(part)
        } else {
            values[field.key] = unwritten(part)
        }
    }
    // Missing numbers and choices have their usual values.
    for (const field of entry.fields) {
        if (values[field.key] === undefined && field.start !== undefined)
            values[field.key] = field.start
    }
    // Only if the window would write the same, can it be changed there.
    const again = build(entry, values)
    const norm = text => text.replace(/\s+/g, "").toUpperCase()
    return again !== "" && norm(again) === norm(formula) ? { entry: entry, values: values } : null
}
