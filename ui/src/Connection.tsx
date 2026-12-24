export type ConnectionState = "off" | "waiting" | "on";

export default function Connection({state, text}: {state: ConnectionState; text: string}) {
  return (
    <div className="status-part">
      <div className={`dot connection-${state}`} />
      <span>{text}</span>
    </div>
  );
}
