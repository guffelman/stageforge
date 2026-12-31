import {useState} from "react";

import {tokensOf} from "../luau/luau";
import {useLatest} from "../state/store";

const LINE = 18;
const LETTER = 7.23;
const GUTTER = 46;
const OVERSCAN = 8;

export default function ScriptView({id, height}: {id: string; height: number}) {
  const {script} = useLatest("markerDetails");
  const [top, setTop] = useState(0);
  if (script === null || script.id !== id || script.reading) return <span className="quiet">Reading the script</span>;
  if (script.problem !== "") return <span className="note problem">{script.problem}</span>;
  const lines = script.text.split("\n");
  const longest = lines.reduce((most, line) => Math.max(most, line.length), 0);
  const first = Math.max(0, Math.floor(top / LINE) - OVERSCAN);
  const last = Math.ceil((top + height) / LINE) + OVERSCAN;
  const isLua = script.language.startsWith("lua");
  return (
    <>
      <span className="quiet">{script.title}</span>
      <div className="code-box" style={{height: Math.min(height, lines.length * LINE), flexShrink: 0}} onScroll={({scrollTop}) => setTop(scrollTop)}>
        <div className="code-page" style={{height: lines.length * LINE, width: longest * LETTER + GUTTER, minWidth: "100%"}}>
          {lines.slice(first, last).map((line, index) => {
            const number = first + index + 1;
            return (
              <div key={number} className="code-line" style={{top: (number - 1) * LINE}}>
                <span className="code-number" style={{width: GUTTER - 12}}>{number}</span>
                <pre className="code-text">
                  {isLua ? tokensOf(line).map((token, at) => <span key={at} style={{color: token.color}}>{token.text}</span>) : line}
                </pre>
              </div>
            );
          })}
        </div>
      </div>
    </>
  );
}
