import type {ReactNode} from "react";

interface Segment<Key> {
  key: Key;
  title: string;
  mark?: ReactNode;
}

interface Props<Key> {
  options: readonly Segment<Key>[];
  value: Key | null;
  onPick: (key: Key) => void;
}

export default function Segments<Key>({options, value, onPick}: Props<Key>) {
  return (
    <div className="segments">
      {options.map(({key, title, mark}) => (
        <button key={String(key)} className={key === value ? "segment on" : "segment"} onClick={() => onPick(key)}>
          {mark}
          <span>{title}</span>
        </button>
      ))}
    </div>
  );
}
