<script lang="ts">
  import { onMount } from 'svelte';
  import RheinturmView from './RheinturmView.svelte';
  import { api, clone, csrf, parseInstant } from './api';
  import { tabs, modes, effects, stateName, positionName } from './labels';
  let config = $state<any>(null),
    draft = $state<any>(null),
    frame = $state<any>(null),
    preview = $state<any>(null),
    status = $state<any>(null);
  let tab = $state('Dashboard'),
    error = $state(''),
    notice = $state(''),
    online = $state(false),
    logged = $state(false),
    setup = $state(false),
    secret = $state(''),
    password = $state(''),
    pending = $state(false);
  let theme = $state('system'),
    profile = $state('day'),
    previewTime = $state('2026-11-29T12:34:56Z'),
    mappingText = $state(''),
    index = $state(0),
    testColor = $state('#FF3000'),
    diagType = $state('locator'),
    selected = $state<any>(null),
    restoreText = $state(''),
    restoreCheck = $state<any>(null),
    presetName = $state(''),
    manual = $state(''),
    ssid = $state(''),
    wifiPassword = $state(''),
    updateFile = $state<File | null>(null);
  let previewRunning = $state(false),
    previewSpeed = $state(1),
    previewBase = 0,
    previewBegan = 0,
    previewBusy = false;
  let stream: EventSource | undefined;
  let poll: ReturnType<typeof setTimeout> | undefined;
  let lastFrame = $state('');
  let mappingValid = $state(false);
  let wizard = $state(0);
  const updateEvents: Record<string, string> = {
    begin: 'Empfang starten',
    complete: 'Empfang abschließen',
    healthy: 'Start bestätigen',
    boot_fail: 'Startfehler',
    abort: 'Abbrechen',
    invalid: 'Ungültige Datei',
  };
  const steps = [
    'Boardprofil prüfen',
    'LED-Anzahl und Farbfolge',
    'Versorgungsbudget',
    'Einzelne LED testen',
    'Datenrichtung prüfen',
    'Gruppen und Ringe zuordnen',
    'RGB- und Segmenttest',
    'Uhrzeit-Vorschau',
    'Profil bestätigen',
  ];
  let unassigned = $derived(
    draft
      ? Array.from({ length: draft.mapping.ledCount }, (_, i) => i).filter(
          (i) =>
            !draft.mapping.positions.some((p: any) => p.ledIndices.includes(i)),
        )
      : [],
  );
  let unassignedAccepted = $state(false);
  let dirty = $derived(
    config && draft && JSON.stringify(config) !== JSON.stringify(draft),
  );
  async function action(fn: () => Promise<void>) {
    error = '';
    notice = '';
    pending = true;
    try {
      await fn();
    } catch (e) {
      error = (e as Error).message;
    } finally {
      pending = false;
    }
  }
  async function load() {
    config = await api('/config');
    draft = clone(config);
    mappingText = JSON.stringify(draft.mapping, null, 2);
    status = await api('/status');
    frame = await api('/frame');
    online = true;
    lastFrame = new Date().toLocaleTimeString('de-DE');
  }
  let refreshing = false;
  function connect() {
    stream?.close();
    stream = new EventSource('/api/v1/events');
    stream.addEventListener('frame', (e) => {
      if (!navigator.onLine) return;
      frame = JSON.parse(e.data);
      online = true;
      lastFrame = new Date().toLocaleTimeString('de-DE');
      if (config && frame.configRevision !== config.revision && !refreshing) {
        refreshing = true;
        const keepDraft = dirty;
        void api('/config')
          .then((current) => {
            config = current;
            if (!keepDraft) {
              draft = clone(current);
              mappingText = JSON.stringify(current.mapping, null, 2);
            } else
              notice =
                'Konfiguration extern geändert. Entwurf beibehalten; vor dem Speichern verwerfen oder Revisionkonflikt auflösen.';
          })
          .catch((e) => (error = e.message))
          .finally(() => (refreshing = false));
      }
    });
    stream.onerror = () => {
      online = false;
      fallback();
    };
  }
  function fallback() {
    if (poll) return;
    poll = setTimeout(async () => {
      poll = undefined;
      try {
        frame = await api('/frame');
        online = true;
        lastFrame = new Date().toLocaleTimeString('de-DE');
      } catch {
        online = false;
      }
      if (!online) fallback();
    }, 2000);
  }
  async function login() {
    await api(setup ? '/auth/setup' : '/auth/login', 'POST', {
      secret,
      password,
    });
    password = '';
    secret = '';
    logged = true;
    await load();
    connect();
  }
  async function save() {
    if (unassigned.length && !unassignedAccepted)
      throw new Error('Unzugeordnete LEDs bitte ausdrücklich bestätigen.');
    config = await api('/config', 'PUT', draft);
    draft = clone(config);
    mappingText = JSON.stringify(draft.mapping, null, 2);
    preview = null;
    notice = 'Konfiguration gespeichert.';
  }
  async function mode(m: string) {
    const next = clone(config);
    next.mode = m;
    config = await api('/config', 'PUT', next);
    if (!dirty) draft = clone(config);
    else draft.mode = m;
  }
  async function showPreview(time = previewTime) {
    preview = await api('/preview', 'POST', {
      timestampUtc: parseInstant(time),
      config: draft,
    });
  }
  async function diagnostic() {
    await api('/diagnostics/start', 'POST', {
      type: diagType,
      index,
      color: testColor,
      duration: diagType === 'load' ? 15 : 30,
      timestampUtc: parseInstant(previewTime),
      group: selected?.id || 'hours_tens',
    });
    notice =
      'Diagnose läuft höchstens 30 Sekunden. Halten Sie die Verbindung aktiv.';
  }
  async function stop() {
    await api('/diagnostics/stop', 'POST', {});
    notice = 'Diagnose beendet.';
  }
  async function download() {
    const backup = await api('/backup');
    const a = document.createElement('a');
    a.href = URL.createObjectURL(
      new Blob([JSON.stringify(backup, null, 2)], { type: 'application/json' }),
    );
    a.download = 'rheinturm-backup.json';
    a.click();
    URL.revokeObjectURL(a.href);
  }
  function preset(name: string) {
    let p = clone(config.profiles[profile]);
    p.effect = 'solid';
    p.color = '#FFF2DC';
    p.separatorColor = '#FF0000';
    if (name === 'Monochrom') p.separatorColor = p.color;
    if (name === 'Tagesregenbogen') p.effect = 'daily_rainbow';
    if (name === 'Regenbogen') p.effect = 'rainbow';
    if (name === 'Farbverlauf') {
      p.effect = 'gradient';
      p.endColor = '#1256A0';
    }
    if (name === 'Ozeanblau') {
      p.color = '#288FCE';
      p.separatorColor = '#20DFBF';
    }
    if (name === 'Weihnachten') {
      p.color = '#FF3020';
      p.separatorColor = '#22BF40';
    }
    draft.profiles[profile] = p;
  }
  function reverse() {
    draft.mapping.positions.forEach(
      (p: any) =>
        (p.ledIndices = p.ledIndices.map(
          (i: number) => draft.mapping.ledCount - 1 - i,
        )),
    );
    mappingText = JSON.stringify(draft.mapping, null, 2);
    mappingValid = false;
  }
  async function system(path: string) {
    if (
      confirm('Diese Aktion verändert den Gerätezustand. Bewusst fortfahren?')
    ) {
      await api(path, 'POST', {
        confirmed: true,
        password: prompt('Admin-Passwort erneut bestätigen'),
      });
      notice = 'Aktion übermittelt.';
    }
  }
  onMount(() => {
    const offline = () => {
      online = false;
      stream?.close();
      fallback();
    };
    const reconnect = () => {
      if (logged) connect();
    };
    window.addEventListener('offline', offline);
    window.addEventListener('online', reconnect);
    const playback = setInterval(async () => {
      if (!previewRunning || !logged || previewBusy) return;
      previewBusy = true;
      try {
        await showPreview(
          new Date(
            previewBase + (performance.now() - previewBegan) * previewSpeed,
          ).toISOString(),
        );
      } catch (e) {
        error = (e as Error).message;
        previewRunning = false;
      } finally {
        previewBusy = false;
      }
    }, 250);
    void action(async () => {
      const state = await api('/auth/state');
      setup = state.setupRequired;
      try {
        await api('/auth/session');
        await load();
        logged = true;
        connect();
      } catch {}
    });
    return () => {
      clearInterval(playback);
      window.removeEventListener('offline', offline);
      window.removeEventListener('online', reconnect);
      stream?.close();
      if (poll) clearTimeout(poll);
    };
  });
  $effect(() => {
    document.documentElement.dataset.theme = theme;
  });
</script>

<svelte:head><meta name="theme-color" content="#111a1d" /></svelte:head>
<header>
  {#if logged}
    <nav aria-label="Hauptnavigation">
      {#each tabs as item}<button
          aria-current={tab === item ? 'page' : undefined}
          class:active={tab === item}
          onclick={() => (tab = item)}>{item}</button
        >{/each}
    </nav>
  {/if}
  <label class="theme"
    >Darstellung <select bind:value={theme}
      ><option value="system">System</option><option value="dark">Dunkel</option
      ><option value="light">Hell</option></select
    ></label
  >
  {#if logged}<div class="connection" class:offline={!online}>
      <strong>{status?.simulator ? 'Simulator' : 'Hardware'}</strong>
      <span
        >{online ? 'Verbunden' : 'Offline · letzter Empfang ' + lastFrame}</span
      >
      <small
        >{status?.simulator
          ? 'Virtuelle Ausgabe'
          : 'Ohne LED-Rückmeldung'}</small
      >
    </div>{/if}
</header>
{#if !logged}
  <main class="login">
    <strong class="brand">Rheinturm · Lichtzeitpegel</strong>
    <h1>{setup ? 'Einrichtung' : 'Anmeldung'}</h1>
    <p>
      {setup
        ? 'Das gerätespezifische Setup-Geheimnis finden Sie im lokalen Terminal bzw. am USB-Seriellanschluss.'
        : 'Melden Sie sich mit Ihrem lokalen Admin-Passwort an.'}
    </p>
    <form
      onsubmit={(e) => {
        e.preventDefault();
        void action(login);
      }}
    >
      {#if setup}<label
          >Setup-Geheimnis<input
            type="password"
            autocomplete="off"
            bind:value={secret}
            required
          /></label
        >{/if}<label
        >Admin-Passwort · mindestens 12 Zeichen<input
          type="password"
          autocomplete={setup ? 'new-password' : 'current-password'}
          minlength="12"
          maxlength="128"
          bind:value={password}
          required
        /></label
      ><button class="primary" disabled={pending}
        >{setup ? 'Einrichtung abschließen' : 'Anmelden'}</button
      >
    </form>
    {#if error}<p role="alert" class="error">{error}</p>{/if}
  </main>
{:else if draft}
  <main class="workspace">
    <section class="controls">
      <h1>{tab}</h1>
      {#if error}<p role="alert" class="error">{error}</p>{/if}{#if notice}<p
          role="status"
          class="notice"
        >
          {notice}
        </p>{/if}
      {#if frame?.diagnosticState}<div class="notice">
          Diagnose aktiv · automatisch begrenzt <button
            onclick={() => action(stop)}>Sofort stoppen</button
          ><button
            onclick={() =>
              action(async () => {
                await api('/diagnostics/heartbeat', 'POST', {});
              })}>Diagnose verlängern</button
          >
        </div>{/if}
      {#if tab === 'Dashboard'}
        <div class="clock">{frame?.localTime || '--:--:--'}</div>
        <p class="muted">
          {config.timezone} · {stateName(frame?.timeState)} · {frame?.activeProfile ===
          'day'
            ? 'Tagprofil'
            : 'Nachtprofil'}
        </p>
        <div class="mode-switch">
          {#each Object.entries(modes) as [key, label]}<button
              aria-pressed={config.mode === key}
              class:active={config.mode === key}
              onclick={() => action(() => mode(key))}>{label}</button
            >{/each}
        </div>
        <div class="digits">
          {#each ['H10', 'H1', 'M10', 'M1', 'S10', 'S1'] as label, i}<div>
              <span>{label}</span><strong>{frame?.digits?.[i] ?? '–'}</strong>
            </div>{/each}
        </div>
        <div class="facts">
          <p>
            Ausgabe <strong
              >{frame?.outputEnabled
                ? 'Freigegeben'
                : 'Sicher ausgeschaltet'}</strong
            >
          </p>
          <p>
            Stromschätzung <strong
              >{frame?.estimatedMa?.toFixed(0)} / {config.hardware.budgetMa} mA {frame?.limited
                ? '· begrenzt'
                : ''}</strong
            >
          </p>
          <p>
            Hardwareprofil <strong
              >{config.hardware.confirmed
                ? 'Bestätigt'
                : 'Inbetriebnahme offen'}</strong
            >
          </p>
        </div>
        <article>
          <h2>Zeitvorschau</h2>
          <p>Die Vorschau verändert weder Systemzeit noch LED-Ausgabe.</p>
          <label
            >UTC-Zeit mit eindeutigem Offset<input
              bind:value={previewTime}
              aria-label="Vorschauzeit"
            /></label
          >
          <div class="buttons">
            <button onclick={() => action(() => showPreview())}
              >Vorschau berechnen</button
            ><button onclick={() => (preview = null)}>Live anzeigen</button>
          </div>
          <div class="buttons">
            <button
              onclick={() => {
                previewBase = Date.parse(previewTime);
                previewBegan = performance.now();
                previewRunning = !previewRunning;
              }}
              >{previewRunning
                ? 'Simulation pausieren'
                : 'Simulation abspielen'}</button
            ><label
              >Tempo<select bind:value={previewSpeed}
                ><option value={1}>1×</option><option value={60}>60×</option
                ><option value={3600}>3600×</option></select
              ></label
            >
          </div>
          <div class="buttons">
            {#each ['00:00:00', '12:34:56', '23:59:59'] as t}<button
                onclick={() =>
                  action(() => showPreview('2026-11-29T' + t + 'Z'))}
                >{t}</button
              >{/each}
          </div>
        </article>
      {:else if tab === 'Beleuchtung'}
        <div class="buttons">
          {#each ['day', 'night'] as p}<button
              class:active={profile === p}
              onclick={() => (profile = p)}
              >{p === 'day' ? 'Tagprofil' : 'Nachtprofil'}</button
            >{/each}
        </div>
        <label
          >Effekt<select bind:value={draft.profiles[profile].effect}
            >{#each Object.entries(effects) as [id, name]}<option value={id}
                >{name}</option
              >{/each}</select
          ></label
        >
        <div class="two">
          {#each [['color', 'Zeitleuchten'], ['separatorColor', 'Trennringe'], ['endColor', 'Verlaufsende']] as [key, label]}{#if key === 'separatorColor' ? draft.mapping.positions.some((p: any) => p.role === 'separator' && !p.color) : key === 'endColor' ? draft.profiles[profile].effect === 'gradient' : ['solid', 'gradient'].includes(draft.profiles[profile].effect)}<label
                >{label}
                <div class="color">
                  <input
                    type="color"
                    bind:value={draft.profiles[profile][key]}
                  /><input
                    aria-label={label + ' Hex'}
                    bind:value={draft.profiles[profile][key]}
                    pattern="#[0-9a-fA-F]{6}"
                  />
                </div></label
              >{/if}{/each}
        </div>
        <label
          >Helligkeit · {draft.profiles[profile].brightness} %<input
            type="range"
            min="0"
            max="100"
            bind:value={draft.profiles[profile].brightness}
          /></label
        >{#if draft.mapping.positions.some((p: any) => p.role === 'separator' && p.brightness === undefined)}<label
            >Trennring-Helligkeit · {draft.profiles[profile]
              .separatorBrightness} %<input
              type="range"
              min="0"
              max="100"
              bind:value={draft.profiles[profile].separatorBrightness}
            /></label
          >{/if}
        <div class="two">
          {#each [['speed', 'Geschwindigkeit', 0, 1, 0.01], ['spread', 'Räumlicher Farbtonabstand', 0, 1, 0.01], ['saturation', 'Sättigung', 0, 1, 0.01], ['hue', 'Startfarbton', 0, 360, 1], ['dailyStep', 'Farbton je Kalendertag', 0, 360, 1], ['transitionMs', 'Übergang in ms', 0, 5000, 100], ['direction', 'Richtung', -1, 1, 2]] as [key, label, min, max, step]}{#if key === 'transitionMs' || (['rainbow', 'daily_rainbow'].includes(draft.profiles[profile].effect) && (['saturation', 'hue'].includes(String(key)) || (key === 'dailyStep' ? draft.profiles[profile].effect === 'daily_rainbow' : draft.profiles[profile].effect === 'rainbow')))}<label
                >{label}<input
                  type="number"
                  min={Number(min)}
                  max={Number(max)}
                  step={Number(step)}
                  bind:value={draft.profiles[profile][key]}
                /></label
              >{/if}{/each}
        </div>
        <label
          ><input type="checkbox" bind:checked={draft.profiles[profile].off} /> Profil
          ausschalten</label
        >
        <article>
          <h2>Ringe und Antennenfeuer</h2>
          {#each draft.mapping.positions.filter( (p: any) => ['separator', 'beacon'].includes(p.role), ) as p}
            <div class="two">
              <label
                ><input
                  type="checkbox"
                  checked={p.enabled !== false}
                  onchange={(e) => (p.enabled = e.currentTarget.checked)}
                />{positionName(p)}</label
              >
              <label
                >Farbe<input
                  type="color"
                  value={p.color || draft.profiles[profile].separatorColor}
                  onchange={(e) => (p.color = e.currentTarget.value)}
                /></label
              >
              <label
                >Eigene Helligkeit in %<input
                  type="number"
                  min="0"
                  max="100"
                  value={p.brightness ??
                    draft.profiles[profile].separatorBrightness}
                  onchange={(e) =>
                    (p.brightness = Number(e.currentTarget.value))}
                /></label
              >
            </div>
          {/each}
        </article>
        <article>
          <h2>Vorlagen</h2>
          <div class="preset-grid">
            {#each ['Original-inspiriert', 'Monochrom', 'Tagesregenbogen', 'Regenbogen', 'Farbverlauf', 'Ozeanblau', 'Weihnachten'] as name}<button
                onclick={() => preset(name)}>{name}</button
              >{/each}
          </div>
          <label
            >Eigene Vorlage<input
              bind:value={presetName}
              maxlength="64"
            /></label
          ><button
            onclick={() => {
              if (presetName.trim()) {
                draft.presets.push({
                  id: crypto.randomUUID(),
                  name: presetName,
                  profile: clone(draft.profiles[profile]),
                });
                presetName = '';
              }
            }}>Vorlage im Entwurf speichern</button
          >{#each draft.presets as p, i}<div class="buttons">
              <input aria-label="Presetname" bind:value={p.name} /><button
                onclick={() => (draft.profiles[profile] = clone(p.profile))}
                >Anwenden</button
              ><button
                onclick={() =>
                  draft.presets.push({
                    ...clone(p),
                    id: crypto.randomUUID(),
                    name: p.name + ' Kopie',
                  })}>Duplizieren</button
              ><button onclick={() => draft.presets.splice(i, 1)}
                >Löschen</button
              >
            </div>{/each}
        </article>
        <button onclick={() => action(() => showPreview())}
          >Entwurf virtuell ansehen</button
        >
      {:else if tab === 'Zeit & Automatik'}
        <label
          >Zeitzone<select bind:value={draft.timezone}
            >{#each ['Europe/Berlin', 'UTC', 'Europe/London', 'America/New_York', 'Asia/Tokyo'] as z}<option
                >{z}</option
              >{/each}</select
          ></label
        >{#each [0, 1] as i}<label
            >NTP-Server {i + 1}<input bind:value={draft.ntp[i]} /></label
          >{/each}<button
          onclick={() =>
            action(async () => {
              await api('/time/sync', 'POST', {});
              notice = 'Synchronisierung angefordert.';
            })}>Jetzt synchronisieren</button
        >
        <p>
          Zeitquelle: {stateName(frame?.timeState)} · Letzter Zeitabgleich: {status?.lastSync ||
            'Keiner'}
        </p>
        <div class="two">
          <label
            >Nachtbeginn · Minuten seit 00:00<input
              type="number"
              min="0"
              max="1439"
              bind:value={draft.nightStart}
            /></label
          ><label
            >Nachtende · Minuten seit 00:00<input
              type="number"
              min="0"
              max="1439"
              bind:value={draft.nightEnd}
            /></label
          >
        </div>
        <label
          ><input type="checkbox" bind:checked={draft.minuteSignal} /> Minutensignal</label
        ><label
          ><input type="checkbox" bind:checked={draft.hourSignal} /> Stundensignal
          (Priorität)</label
        >
        <article>
          <h2>Manuelle Notfallzeit</h2>
          <p>
            Ungenaue Zeitquelle. NTP darf sie bei erfolgreichem Abgleich
            ersetzen.
          </p>
          <label
            >UTC mit Offset<input
              bind:value={manual}
              placeholder="2026-11-29T12:00:00Z"
            /></label
          ><button
            onclick={() =>
              action(async () => {
                await api('/time/manual', 'POST', {
                  timestampUtc: parseInstant(manual),
                });
                notice = 'Manuelle Zeit gesetzt.';
              })}>Zeit bewusst setzen</button
          >
        </article>
      {:else if tab === 'Diagnose'}
        <article>
          <h2>Inbetriebnahme · {wizard + 1} / {steps.length}</h2>
          <p>{steps[wizard]}</p>
          <p>
            {#if status?.board}
              {status.board.chip.toUpperCase()} · {status.board.flashMiB} MiB · GPIO
              {status.board.ledGpio} · {status.board.dma ? 'RMT/DMA' : 'RMT'} · PL9823.
            {:else}
              Referenz: ESP32-S3 · 8 MiB · GPIO 48 vorläufig · RMT/DMA · PL9823.
            {/if}
            Reale Versorgung und Signalqualität messen.
          </p>
          <div class="buttons">
            <button disabled={wizard === 0} onclick={() => wizard--}
              >Zurück</button
            >{#if wizard < 8}<button onclick={() => wizard++}
                >Nächster Schritt</button
              >{:else}<button
                onclick={() => {
                  draft.hardware.confirmed = true;
                  notice =
                    'Bestätigung im Entwurf. Erst nach Prüfung aller Tests speichern.';
                }}>Geprüftes Profil bestätigen</button
              >{/if}
          </div>
        </article>
        <div class="two">
          <label
            >Farbfolge<select bind:value={draft.hardware.order}
              ><option>GRB</option><option>RGB</option></select
            ></label
          ><label
            >Strombudget mA<input
              type="number"
              bind:value={draft.hardware.budgetMa}
            /></label
          ><label
            >Ruhestrom je LED mA<input
              type="number"
              step="0.1"
              bind:value={draft.hardware.idleMa}
            /></label
          ><label
            >Kanalstrom mA<input
              type="number"
              bind:value={draft.hardware.channelMa}
            /></label
          ><label
            >Gamma<input
              type="number"
              step="0.1"
              bind:value={draft.hardware.gamma}
            /></label
          >
        </div>
        <h2>Kontrollierter Test</h2>
        <label
          >Testmuster<select bind:value={diagType}
            ><option value="locator">Einzel-LED</option><option value="chase"
              >Lauflicht</option
            ><option value="all">Alle LEDs (8 %)</option><option value="rgb"
              >Farbtest (8 %)</option
            ><option value="group">Ausgewählte Position</option><option
              value="time">Zeit-Test (UTC-Vorschauzeit)</option
            ><option value="load">Belastungstest (15 s)</option></select
          ></label
        >
        <div class="two">
          <label
            >Physischer Index<input
              type="number"
              min="0"
              max={draft.mapping.ledCount - 1}
              bind:value={index}
            /></label
          ><label>Testfarbe<input type="color" bind:value={testColor} /></label>
        </div>
        <div class="buttons">
          <button onclick={() => action(diagnostic)}
            >Test explizit starten</button
          ><button class="danger" onclick={() => action(stop)}>Stoppen</button>
        </div>
        <h2>LED-Mapping</h2>
        {#if unassigned.length}<p class="notice">
            Unzugeordnete physische LEDs: {unassigned.join(', ')}. Diese bleiben
            schwarz.
          </p>
          <label
            ><input type="checkbox" bind:checked={unassignedAccepted} /> Unbelegte
            LEDs ausdrücklich bestätigen</label
          >{/if}
        <button
          onclick={() =>
            action(async () => {
              draft.mapping = await api('/mapping/reference');
              mappingText = JSON.stringify(draft.mapping, null, 2);
              mappingValid = false;
            })}>Referenzmapping wiederherstellen</button
        >
        <label
          >LED-Anzahl<input
            type="number"
            min="1"
            max="256"
            bind:value={draft.mapping.ledCount}
          /></label
        >
        <details>
          <summary>Positionen und Ringpixel bearbeiten</summary
          >{#each draft.mapping.positions as p}<div class="mapping-row">
              <strong>{positionName(p)} · {p.id}</strong><label
                >Physische Indizes (Komma oder Bereich)<input
                  value={p.ledIndices.join(',')}
                  onchange={(e) => {
                    try {
                      p.ledIndices = e.currentTarget.value
                        .split(',')
                        .flatMap((part) => {
                          const bounds = part.trim().split('-').map(Number);
                          if (bounds.length === 1) return bounds;
                          if (
                            bounds.length !== 2 ||
                            bounds[1] < bounds[0] ||
                            bounds[1] - bounds[0] > 255
                          )
                            throw new Error('Bereich ungültig');
                          return Array.from(
                            { length: bounds[1] - bounds[0] + 1 },
                            (_, i) => bounds[0] + i,
                          );
                        });
                      mappingText = JSON.stringify(draft.mapping, null, 2);
                    } catch (e) {
                      error = (e as Error).message;
                    }
                  }}
                /></label
              ><label
                >Vertikale Geometrie<input
                  type="number"
                  min="0"
                  max="1"
                  step="0.001"
                  bind:value={p.y}
                /></label
              >
            </div>{/each}
        </details>
        <p>
          Zuordnung und Geometrie bleiben von der Datenrichtung unabhängig.
          Unbelegte LEDs bleiben schwarz.
        </p>
        <div class="buttons">
          <button onclick={reverse}>Datenrichtung umkehren</button><button
            onclick={() => {
              draft.mapping = clone(config.mapping);
              mappingText = JSON.stringify(draft.mapping, null, 2);
            }}>Verwerfen</button
          >
        </div>
        <label
          >Mapping-Entwurf (JSON)<textarea
            rows="12"
            bind:value={mappingText}
            oninput={() => (mappingValid = false)}
          ></textarea></label
        ><button
          onclick={() =>
            action(async () => {
              const next = clone(draft);
              next.mapping = JSON.parse(mappingText);
              await api('/config/validate', 'POST', next);
              draft = next;
              mappingValid = true;
              notice = 'Mapping gültig. Zum Übernehmen speichern.';
            })}>Mapping validieren</button
        >{#if mappingValid}<p>✓ Entwurf validiert</p>{/if}
        <details>
          <summary>Zugängliche Positionsliste</summary
          >{#each draft.mapping.positions as p}<button
              class="position"
              onclick={() => {
                selected = p;
                index = p.ledIndices[0];
              }}>{p.id} → {p.ledIndices.join(', ')}</button
            >{/each}
        </details>
      {:else if tab === 'System'}
        <div class="facts">
          <p>Firmware / UI <strong>{status?.version}</strong></p>
          <p>
            Ausgabe <strong
              >{status?.simulator
                ? 'Virtueller Adapter'
                : status?.board?.dma
                  ? 'RMT / DMA'
                  : 'RMT'}</strong
            >
          </p>
          <p>Laufzeit <strong>{Math.floor(status?.uptime || 0)} s</strong></p>
          <p>
            Firmwareaktualisierung <strong
              >{stateName(status?.update?.state)}</strong
            >
          </p>
        </div>
        <label>Hostname<input bind:value={draft.hostname} /></label>
        {#each status?.warnings || [] as warning}<p class="error" role="alert">
            {warning}
          </p>{/each}
        <h2>WLAN</h2>
        <button
          onclick={() =>
            action(async () => {
              const r = await api('/network/scan', 'POST', {});
              notice =
                (r.scanning ? 'Suche läuft. ' : '') +
                (r.networks?.length
                  ? r.networks
                      .map((n: any) => n.ssid || 'Verborgenes Netz')
                      .join(', ')
                  : 'Noch keine Netze gefunden.');
            })}>Netze suchen</button
        ><label>SSID (auch verborgen)<input bind:value={ssid} /></label><label
          >WLAN-Passwort<input
            type="password"
            bind:value={wifiPassword}
          /></label
        ><button
          onclick={() =>
            action(async () => {
              await api('/network/configure', 'POST', {
                ssid,
                password: wifiPassword,
              });
              wifiPassword = '';
              notice = 'Verbindungsversuch gestartet.';
            })}>WLAN einrichten</button
        >
        <article>
          <h2>Backup & Wiederherstellung</h2>
          <p>Export ohne WLAN-Passwort und ohne Admin-Zugangsdaten.</p>
          <button onclick={() => action(download)}>Backup herunterladen</button
          ><label
            >Backup-JSON<textarea
              rows="6"
              bind:value={restoreText}
              oninput={() => (restoreCheck = null)}
            ></textarea></label
          ><button
            onclick={() =>
              action(async () => {
                restoreCheck = await api(
                  '/restore/validate',
                  'POST',
                  JSON.parse(restoreText),
                );
                notice =
                  'Vorabprüfung erfolgreich. Hardwarefreigabe wird zurückgesetzt.';
              })}>Import prüfen</button
          >{#if restoreCheck}<p>
              Revision {restoreCheck.beforeRevision} → Import. Hardwareänderung:
              {restoreCheck.hardwareReconfirmation ? 'Ja' : 'Nein'}
            </p>
            <button
              onclick={() =>
                action(async () => {
                  const b = JSON.parse(restoreText);
                  b.config.revision = config.revision;
                  await api('/restore', 'POST', { ...b, confirmed: true });
                  await load();
                  restoreCheck = null;
                })}>Geprüften Import bestätigen</button
            >{/if}
        </article>
        <article>
          <h2>Firmware-Update</h2>
          <p>
            Gemeinsames App-/UI-Image. Physischer Rollback muss auf dem ESP32
            geprüft werden.
          </p>
          <label
            >Firmware-Datei (.bin)<input
              type="file"
              accept=".bin"
              onchange={(e) =>
                (updateFile = e.currentTarget.files?.[0] || null)}
            /></label
          ><button
            disabled={!updateFile || status?.simulator}
            onclick={() =>
              action(async () => {
                if (confirm('Firmware aktualisieren und neu starten?')) {
                  const r = await fetch('/api/v1/update', {
                    method: 'POST',
                    headers: {
                      'X-CSRF-Token': csrf,
                      'X-Update-Confirm': 'yes',
                    },
                    body: updateFile,
                  });
                  if (!r.ok) throw new Error(await r.text());
                  notice = 'Image validiert, Neustart ausstehend.';
                }
              })}>Firmware hochladen</button
          >{#if status?.simulator}<p>Simulator: kein Flash verfügbar.</p>
            <div class="buttons">
              {#each ['begin', 'complete', 'healthy', 'boot_fail', 'abort', 'invalid'] as event}<button
                  onclick={() =>
                    action(async () => {
                      await api('/sim/update', 'POST', { event });
                      status = await api('/status');
                    })}>{updateEvents[event]}</button
                >{/each}
            </div>{/if}
        </article>
        <article>
          <h2>Admin-Passwort ändern</h2>
          <label
            >Bisheriges Passwort<input
              type="password"
              bind:value={secret}
            /></label
          ><label
            >Neues Passwort<input
              type="password"
              minlength="12"
              bind:value={password}
            /></label
          ><button
            onclick={() =>
              action(async () => {
                await api('/auth/password', 'POST', {
                  currentPassword: secret,
                  password,
                });
                secret = '';
                password = '';
                logged = false;
                stream?.close();
              })}>Passwort ändern und abmelden</button
          >
        </article>
        <h2>Systemaktionen</h2>
        <div class="buttons">
          <button onclick={() => action(() => system('/system/restart'))}
            >Neustart</button
          ><button onclick={() => action(() => system('/network/reset'))}
            >WLAN zurücksetzen</button
          ><button onclick={() => action(() => system('/update/rollback'))}
            >Vorherige gültige Firmware</button
          ><button onclick={() => action(() => system('/system/config-reset'))}
            >Konfiguration zurücksetzen</button
          ><button
            class="danger"
            onclick={() => action(() => system('/system/factory-reset'))}
            >Werkseinstellungen</button
          ><button
            onclick={() =>
              action(async () => {
                await api('/auth/logout', 'POST', {});
                logged = false;
                stream?.close();
              })}>Abmelden</button
          >
        </div>
      {/if}
      {#if dirty}<div class="save-bar">
          <span>Ungespeicherter Entwurf · Revision {config.revision}</span
          ><button
            onclick={() => {
              draft = clone(config);
              mappingText = JSON.stringify(draft.mapping, null, 2);
              preview = null;
            }}>Verwerfen</button
          ><button
            class="primary"
            disabled={pending}
            onclick={() => action(save)}>Speichern</button
          >
        </div>{/if}
    </section>
    <aside class="twin">
      <div class="twin-head">
        <span>Digitaler Zwilling</span><span class="badge"
          >{preview
            ? 'Vorschau'
            : frame?.diagnosticState
              ? 'Diagnose'
              : 'Live'}</span
        >
      </div>
      {#if (preview ? draft.mapping : config.mapping).schemaVersion === 1}<p
          class="muted"
        >
          Altbestand: individuelles Mapping. Für den 75-LED-Aufbau
          Referenzprofil laden und neu zuordnen.
        </p>{:else if draft.mapping.provisional}<p class="muted">
          Vorläufiges Mapping · Montagezuordnung ausstehend
        </p>{/if}
      <RheinturmView
        mapping={preview || tab === 'Diagnose' ? draft.mapping : config.mapping}
        frame={preview ||
          (frame?.mappingRevision === config.revision &&
          JSON.stringify(draft.mapping) === JSON.stringify(config.mapping)
            ? frame
            : null)}
        technical={tab === 'Diagnose'}
        onselect={(p) => {
          selected = p;
          index = p.ledIndices[0];
        }}
      />
      <div class="twin-caption">
        <strong>{preview?.localTime || frame?.localTime}</strong><span
          >{preview
            ? 'Virtuell · keine physische Ausgabe'
            : 'RGB-Befehle · kein LED-Feedback'}</span
        >{#if preview}<button onclick={() => (preview = null)}
            >Zur Live-Ansicht</button
          >{/if}
      </div>
    </aside>
  </main>
{/if}
<footer>
  Version {__APP_VERSION__} · Release Candidate · Hardwareabnahme ausstehend
</footer>
