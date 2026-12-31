import {useDraft} from "../state/typing";

export default function TextField({value, onCommit}: {value: string; onCommit: (value: string) => void}) {
  const {shown, setDraft, commit} = useDraft(value, onCommit);

  return (
    <input
      className="input"
      value={shown}
      onChange={(event) => setDraft(event.target.value)}
      onBlur={() => commit()}
      onKeyDown={(event) => {
        if (event.key === "Enter") commit();
      }}
    />
  );
}
