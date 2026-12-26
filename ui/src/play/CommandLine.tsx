import {useState} from "react";

import type {Send} from "../state/protocol";

export default function CommandLine({connected, send}: {connected: boolean; send: Send}) {
  const [code, setCode] = useState("");
  const [past, setPast] = useState<string[]>([]);
  const [back, setBack] = useState(0);

  const run = () => {
    const text = code.trim();
    if (text === "") return;
    send({type: "runCode", code: text});
    setPast((before) => [...before.filter((each) => each !== text), text]);
    setBack(0);
    setCode("");
  };
  const recall = (step: number) => {
    const next = Math.max(0, Math.min(past.length, back + step));
    setBack(next);
    setCode(next === 0 ? "" : (past[past.length - next] ?? ""));
  };

  return (
    <div className="command-line">
      <span className="prompt">{">"}</span>
      <input
        className="search-input"
        placeholder={connected ? "Run Luau in the game, for example Player.get_position()" : "Press Play to run Luau in the game"}
        value={code}
        onChange={(event) => setCode(event.target.value)}
        onKeyDown={(event) => {
          if (event.key === "Enter") run();
          if (event.key === "ArrowUp") recall(1);
          if (event.key === "ArrowDown") recall(-1);
        }}
      />
    </div>
  );
}
