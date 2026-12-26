import {useState} from "react";

export default function TextField({value, onCommit}: {value: string; onCommit: (value: string) => void}) {
  const [draft, setDraft] = useState<string | null>(null);

  const commit = () => {
    setDraft(null);
    if (draft !== null && draft !== value) onCommit(draft);
  };

  return (
    <input
      className="input"
      value={draft ?? value}
      onChange={(event) => setDraft(event.target.value)}
      onBlur={commit}
      onKeyDown={(event) => {
        if (event.key === "Enter") commit();
      }}
    />
  );
}
