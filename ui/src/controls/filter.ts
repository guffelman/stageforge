import {useMemo, useState} from "react";

export interface Choice<T> {
  key: string;
  title: string;
  color: string;
  test: (item: T) => boolean;
}

export interface Filter<T> {
  words: string;
  setWords: (words: string) => void;
  choices: (Choice<T> & {count: number})[];
  on: ReadonlySet<string>;
  turn: (key: string) => void;
  clear: () => void;
  active: boolean;
  shown: T[];
}

export function toggled<T>(set: ReadonlySet<T>, value: T): ReadonlySet<T> {
  const next = new Set(set);
  if (!next.delete(value)) next.add(value);
  return next;
}

export function matcher(search: string): (text: string) => boolean {
  const words = search.trim().toLowerCase().split(/\s+/);
  return (text) => {
    const lower = text.toLowerCase();
    return words.every((word) => lower.includes(word));
  };
}

export function useFilter<T>(items: T[], choices: Choice<T>[], textOf: (item: T) => string): Filter<T> {
  const [words, setWords] = useState("");
  const [on, setOn] = useState<ReadonlySet<string>>(new Set());
  const counted = useMemo(
    () => choices.map((choice) => ({...choice, count: items.filter(choice.test).length})).filter(({count, key}) => count > 0 || on.has(key)),
    [items, choices, on],
  );
  const shown = useMemo(() => {
    const matches = matcher(words);
    const picked = choices.filter(({key}) => on.has(key));
    return items.filter((item) => matches(textOf(item)) && (picked.length === 0 || picked.some(({test}) => test(item))));
  }, [items, choices, textOf, words, on]);
  const turn = (key: string) => setOn(toggled(on, key));
  const clear = () => {
    setWords("");
    setOn(new Set());
  };
  return {words, setWords, choices: counted, on, turn, clear, active: words.trim() !== "" || on.size > 0, shown};
}
