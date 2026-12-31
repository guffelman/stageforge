import {type ReactNode, useState} from "react";

interface Props {
  className: string;
  sure: string;
  onSure: () => void;
  children: ReactNode;
}

export default function SureButton({className, sure, onSure, children}: Props) {
  const [isAsking, setIsAsking] = useState(false);
  return (
    <button className={className} onClick={() => (isAsking ? onSure() : setIsAsking(true))} onPointerLeave={() => setIsAsking(false)}>
      {isAsking ? <span>{sure}</span> : children}
    </button>
  );
}
