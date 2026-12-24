import type {ReactNode} from "react";

import {useKeys} from "./useKeys";

interface Props {
  className: string;
  onClose: () => void;
  children: ReactNode;
}

export default function Popover({className, onClose, children}: Props) {
  useKeys({Escape: onClose});
  return (
    <>
      <div className="menu-shade" onPointerDown={onClose} />
      <div className={className}>{children}</div>
    </>
  );
}
