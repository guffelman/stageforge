import type {Message} from "./protocol";

const HINTS = [
  ["WASD", "Fly"],
  ["Q E", "Down, up"],
  ["Right mouse", "Look"],
  ["Shift", "Faster"],
] as const;

export default function StatusBar({message}: {message: Message | null}) {
  if (message !== null) {
    return (
      <div className="status">
        <span className={message.failed ? "error" : ""}>{message.text}</span>
      </div>
    );
  }
  return (
    <div className="status">
      {HINTS.map(([key, meaning]) => (
        <div key={key} className="hint">
          <span className="key">{key}</span>
          <span>{meaning}</span>
        </div>
      ))}
    </div>
  );
}
