import {COLORS} from "../controls/Icon";
import type {Triple} from "../state/protocol";

export interface Token {
  text: string;
  color: string;
}

const KEYWORDS = new Set([
  "and", "break", "continue", "do", "else", "elseif", "end", "export", "false", "for", "function", "if", "in", "local",
  "nil", "not", "or", "repeat", "return", "self", "then", "true", "type", "until", "while",
]);
const TOKEN = /(--.*)|("(?:[^"\\]|\\.)*"?|'(?:[^'\\]|\\.)*'?|`(?:[^`\\]|\\.)*`?)|(\b0[xX][0-9a-fA-F_]+|\b\d[\d_]*\.?\d*(?:e[+-]?\d+)?)|([A-Za-z_]\w*)(?=(\s*[({"])?)|(\s+|[^\sA-Za-z_0-9"'`]+)/g;

const COMMENT = "#7d8590";
const TEXT = "#a5d6a7";
const NUMBER = "#f2b833";
const KEYWORD = "#d58cff";
const CALL = "#79b8ff";

export function tokensOf(line: string): Token[] {
  return [...line.matchAll(TOKEN)].map(([text, comment, quoted, number, word, call]) => {
    if (comment !== undefined) return {text, color: COMMENT};
    if (quoted !== undefined) return {text, color: TEXT};
    if (number !== undefined) return {text, color: NUMBER};
    if (word !== undefined && KEYWORDS.has(word)) return {text, color: KEYWORD};
    return {text, color: call !== undefined ? CALL : COLORS.text};
  });
}

export const INDENT = "    ";

export const usesTabs = (text: string) => /^\t/m.test(text);
export const withSpaces = (text: string) => text.replace(/^[\t ]+/gm, (start) => start.replaceAll("\t", INDENT));
export const withTabs = (text: string) => text.replace(/^ +/gm, (start) => start.replaceAll(INDENT, "\t"));

export const spotCode = (point: Triple) => {
  const [x, y, z] = point.map(Math.round);
  return `{ x = ${x}, y = ${y}, z = ${z} }`;
};
