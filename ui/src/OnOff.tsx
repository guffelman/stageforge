export default function OnOff({on, onChange}: {on: boolean; onChange: (on: boolean) => void}) {
  return (
    <button className={on ? "switch on" : "switch"} onClick={() => onChange(!on)}>
      <div className="switch-knob" />
    </button>
  );
}
