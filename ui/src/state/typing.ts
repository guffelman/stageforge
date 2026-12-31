import {useLayoutEffect, useState} from "react";

const fields = new Set<() => void>();

export const finishFields = () => [...fields].forEach((finish) => finish());

export function useFinish(finish: () => void) {
  useLayoutEffect(() => {
    fields.add(finish);
    return () => {
      fields.delete(finish);
    };
  });
}

export function useDraft(value: string, onCommit: (value: string) => void) {
  const [draft, setDraft] = useState<string | null>(null);
  const shown = draft ?? value;
  const hand = (next: string) => {
    if (next !== value) onCommit(next);
  };
  useFinish(() => hand(shown));
  const commit = (next = shown) => {
    setDraft(null);
    hand(next);
  };
  return {shown, setDraft, commit};
}
