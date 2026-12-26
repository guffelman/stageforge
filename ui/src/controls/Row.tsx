import type {ReactNode} from "react";

export default function Row({label, children}: {label: string; children: ReactNode}) {
  return (
    <div className="row">
      <span className="row-label">{label}</span>
      <div className="row-value">{children}</div>
    </div>
  );
}
