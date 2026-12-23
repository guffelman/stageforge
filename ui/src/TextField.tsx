import {useEffect, useState} from "react";

export default function TextField({value, onCommit}: {value: string; onCommit: (value: string) => void}) {
  const [draft, setDraft] = useState(value);
  useEffect(() => setDraft(value), [value]);

  const commit = () => {
    if (draft === value) return;
    setDraft(value);
    onCommit(draft);
  };

  return (
    <input
      className="input"
      value={draft}
      onChange={(event) => setDraft(event.target.value)}
      onBlur={commit}
      onKeyDown={(event) => {
        if (event.key === "Enter") commit();
      }}
    />
  );
}
