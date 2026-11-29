export const tabs = [
  'Dashboard',
  'Beleuchtung',
  'Zeit & Automatik',
  'Diagnose',
  'System',
];
export const modes: Record<string, string> = {
  auto: 'Automatik',
  day: 'Tag',
  night: 'Nacht',
  off: 'Aus',
};
export const effects: Record<string, string> = {
  solid: 'Einfarbig',
  daily_rainbow: 'Tagesregenbogen',
  rainbow: 'Regenbogen',
  gradient: 'Farbverlauf',
};

export function stateName(value: string | undefined) {
  const names: Record<string, string> = {
    unsynced: 'Nicht synchronisiert',
    synced: 'Synchronisiert',
    manual: 'Manuell gesetzt',
    holdover: 'Letzte Zeit fortgeführt',
    preview: 'Vorschau',
    idle: 'Bereit',
    receiving: 'Wird empfangen',
    pending_verification: 'Prüfung ausstehend',
    healthy: 'Betriebsbereit',
    valid: 'Start bestätigt',
    rolled_back: 'Vorherige Version wiederhergestellt',
    failed: 'Fehlgeschlagen',
  };
  return value ? names[value] || value : 'Unbekannt';
}
export function positionName(p: any) {
  if (p.role === 'beacon') return 'Antennenfeuer';
  if (p.role === 'reserve') return 'Reserve';
  if (p.id === 'ring_upper') return 'Oberer Trennring';
  if (p.id === 'ring_lower') return 'Unterer Trennring';
  const names: Record<string, string> = {
    hours_tens: 'Stundenzehner',
    hours_ones: 'Stundeneiner',
    minutes_tens: 'Minutenzehner',
    minutes_ones: 'Minuteneiner',
    seconds_tens: 'Sekundenzehner',
    seconds_ones: 'Sekundeneiner',
  };
  return names[p.group]
    ? names[p.group] + ' ' + (p.rank + 1)
    : p.role === 'separator'
      ? 'Trennleuchten'
      : 'Zusatzleuchte';
}
