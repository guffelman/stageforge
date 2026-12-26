import type {CrElement} from "@getcreact/creact";
import {useRef, useState} from "react";

import Picker from "../../controls/Picker";
import {WORDS} from "./talks";

const LINE = 17;
const LETTERS = 58;

const linesOf = (text: string) => text.split("\n").reduce((sum, line) => sum + Math.max(1, Math.ceil(line.length / LETTERS)), 0);

export default function TalkText({text, onCommit}: {text: string; onCommit: (text: string) => void}) {
  const [draft, setDraft] = useState<string | null>(null);
  const caret = useRef(text.length);
  const field = useRef<CrElement>(null);
  const shown = draft ?? text;
  const commit = (next: string) => {
    setDraft(null);
    if (next !== text) onCommit(next);
  };
  return (
    <div className="talk-text">
      <textarea
        ref={field}
        className="talk-field"
        style={{height: linesOf(shown) * LINE + 14}}
        placeholder="What is said. An empty line starts a new box."
        value={shown}
        onChange={(event) => setDraft(event.target.value)}
        onSelect={() => (caret.current = field.current?.selectionStart ?? shown.length)}
        onBlur={() => commit(shown)}
      />
      <Picker
        value="Insert"
        options={WORDS}
        onPick={(word) => commit(`${shown.slice(0, caret.current)}{${word}}${shown.slice(caret.current)}`)}
      />
    </div>
  );
}
