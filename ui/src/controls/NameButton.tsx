import {useState} from "react";

import Icon, {type IconName} from "./Icon";

interface Props {
  icon: IconName;
  title: string;
  hint: string;
  onName: (name: string) => void;
}

export default function NameButton({icon, title, hint, onName}: Props) {
  const [name, setName] = useState<string | null>(null);
  if (name === null) {
    return (
      <button className="action" onClick={() => setName("")}>
        <Icon name={icon} size={12} />
        <span>{title}</span>
      </button>
    );
  }
  const finish = () => {
    if (name.trim() !== "") onName(name.trim());
    setName(null);
  };
  return (
    <input
      className="input folder-name"
      autoFocus
      placeholder={hint}
      value={name}
      onChange={(event) => setName(event.target.value)}
      onBlur={finish}
      onKeyDown={({key}) => {
        if (key === "Enter") finish();
        if (key === "Escape") setName(null);
      }}
    />
  );
}
