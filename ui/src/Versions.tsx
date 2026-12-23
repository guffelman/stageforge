import type {Send} from "./protocol";

interface Props {
  layers: number[];
  shown: number | null;
  send: Send;
}

export default function Versions({layers, shown, send}: Props) {
  if (layers.length < 2) return null;
  return (
    <div className="versions">
      <span className="quiet">Version</span>
      {[...layers, null].map((layer) => (
        <div
          key={layer ?? "all"}
          className={layer === shown ? "version active" : "version"}
          onClick={() => send({type: "layer", layer})}
        >
          {layer ?? "All"}
        </div>
      ))}
    </div>
  );
}
