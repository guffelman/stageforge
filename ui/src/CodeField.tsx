import type {CrElement} from "@getcreact/creact";
import {useEffect, useRef, useState} from "react";

import {choicesOf, wordAt, type Choice, type Word} from "./choices";
import CodeHints from "./CodeHints";
import {INDENT, tokensOf} from "./luau";
import type {ScriptHint} from "./protocol";
import {missingModules} from "./scriptApi";

const LINE = 18;
const LETTER = 7.23;
const GUTTER = 46;
const OVERSCAN = 8;
const EDGE = 24;

export interface Caret {
  at: number;
  moved: boolean;
}

interface Props {
  text: string;
  problemLine: number | null;
  problemLines: Set<number | null>;
  hints: ScriptHint[];
  height: number;
  caret: {current: Caret};
  onChange: (text: string) => void;
  onAsk: (text: string, at: number) => void;
}

export default function CodeField({text, problemLine, problemLines, hints, height, caret, onChange, onAsk}: Props) {
  const [top, setTop] = useState(0);
  const [word, setWord] = useState<Word | null>(null);
  const box = useRef<CrElement>(null);
  const field = useRef<CrElement>(null);
  const lines = text.split("\n");
  const longest = lines.reduce((most, line) => Math.max(most, line.length), 0);
  const first = Math.max(0, Math.floor(top / LINE) - OVERSCAN);
  const last = Math.ceil((top + height) / LINE) + OVERSCAN;
  const size = {height: Math.max(height - EDGE, lines.length * LINE + EDGE), width: Math.max(600, longest * LETTER + 80)};

  const showCaret = () => {
    const at = field.current?.selectionStart ?? null;
    if (at === null || box.current === null) return;
    const line = (text.slice(0, at).split("\n").length - 1) * LINE;
    if (line < top) box.current.scrollTop = line;
    if (line + LINE + EDGE > top + height) box.current.scrollTop = line + LINE + EDGE - height;
  };

  useEffect(() => {
    if (!caret.current.moved || field.current === null) return;
    const {at} = caret.current;
    field.current.focus();
    field.current.setSelectionRange(at, at);
    caret.current = {at, moved: false};
  });
  useEffect(() => {
    if (problemLine !== null && box.current !== null) box.current.scrollTop = Math.max(0, problemLine * LINE - height / 2);
  }, [problemLine]);
  useEffect(showCaret, [text]);

  const typed = (next: string) => {
    onChange(next);
    const at = field.current?.selectionStart ?? null;
    const now = at === null ? null : wordAt(next, at);
    if (at !== null && now !== null && now.start !== word?.start) onAsk(next, at);
    setWord(now);
  };

  const pick = ({name, needs}: Choice) => {
    if (word === null) return;
    const head = needs === null ? "" : missingModules(text, [needs]);
    caret.current = {at: head.length + word.start + name.length, moved: true};
    setWord(null);
    onChange(head + text.slice(0, word.start) + name + text.slice(word.start + word.text.length));
  };

  const choices = word === null ? [] : choicesOf(hints, word);
  const above = word === null ? [] : text.slice(0, word.start).split("\n");

  const insert = (added: string, start: number, end: number) => {
    caret.current = {at: start + added.length, moved: true};
    onChange(text.slice(0, start) + added + text.slice(end));
  };

  return (
    <div ref={box} className="code-box" style={{height}} onScroll={({scrollTop}) => setTop(scrollTop)}>
      <div className="code-page" style={{height: size.height, width: size.width + GUTTER, minWidth: "100%"}}>
        {lines.slice(first, last).map((line, index) => {
          const number = first + index + 1;
          return (
            <div key={number} className={problemLines.has(number) ? "code-line wrong" : "code-line"} style={{top: (number - 1) * LINE}}>
              <span className="code-number" style={{width: GUTTER - 12}}>{number}</span>
              <pre className="code-text">
                {tokensOf(line).map((token, at) => (
                  <span key={at} style={{color: token.color}}>{token.text}</span>
                ))}
              </pre>
            </div>
          );
        })}
        <textarea
          ref={field}
          className="code-field"
          style={{left: GUTTER, width: size.width, height: size.height}}
          value={text}
          onChange={(event) => typed(event.target.value)}
          onBlur={() => setWord(null)}
          onPointerDown={() => setWord(null)}
          onSelect={() => {
            const at = field.current?.selectionStart ?? null;
            if (at !== null && !caret.current.moved) caret.current = {at, moved: false};
            showCaret();
          }}
          onKeyDown={(event) => {
            const {selectionStart, selectionEnd} = field.current ?? {selectionStart: null, selectionEnd: null};
            if (selectionStart === null || selectionEnd === null) return;
            if (event.key === "Tab") {
              event.preventDefault();
              insert(INDENT, selectionStart, selectionEnd);
            }
            if (event.key === "Enter") {
              const line = text.slice(text.lastIndexOf("\n", selectionStart - 1) + 1, selectionStart);
              event.preventDefault();
              insert(`\n${/^\s*/.exec(line)?.[0] ?? ""}`, selectionStart, selectionEnd);
            }
          }}
        />
        {choices.length > 0 && (
          <CodeHints
            key={word?.start}
            choices={choices}
            left={GUTTER + (above[above.length - 1]?.length ?? 0) * LETTER}
            line={{top: (above.length - 1) * LINE, bottom: above.length * LINE}}
            view={{top, bottom: top + height}}
            onPick={pick}
            onClose={() => setWord(null)}
          />
        )}
      </div>
    </div>
  );
}
