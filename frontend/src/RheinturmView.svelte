<script lang="ts">
  import { rgb } from './api';
  import { positionName } from './labels';
  let {
    mapping,
    frame,
    technical = false,
    onselect = (_: any) => {},
  }: {
    mapping: any;
    frame: any;
    technical?: boolean;
    onselect?: (p: any) => void;
  } = $props();
  const uid = $props.id();
  let selected = $state<any>(null);
  // Display-only exposure: preserve RGB ratios/hue, lift dim nonzero frames.
  // This never changes API pixels, firmware brightness or the clock mask.
  function appearance(pixel: number[] | undefined) {
    if (!pixel) return null;
    const peak = Math.max(...pixel);
    if (peak === 0) return null;
    const exposure = ((0.78 + 0.22 * Math.pow(peak / 255, 0.35)) * 255) / peak;
    const channels = pixel.map((value) => Math.round(value * exposure));
    return {
      color: rgb(channels),
      core: rgb(channels.map((value) => Math.round(210 + (value * 45) / 255))),
    };
  }
  function select(p: any) {
    selected = p;
    onselect(p);
  }
</script>

<div class="tower-wrap">
  <svg
    viewBox="0 0 260 1000"
    preserveAspectRatio="xMidYMid meet"
    role="img"
    aria-label="Rheinturm: Krone, Antenne, Doppeldach, Restaurantkorb, Terrasse und konischer Schaft mit Lichtzeitpegel"
  >
    <defs>
      <linearGradient id="{uid}-metal"
        ><stop stop-color="#626b6b" /><stop
          offset=".27"
          stop-color="#b6bcb6"
        /><stop offset=".48" stop-color="#d1d2c7" /><stop
          offset=".7"
          stop-color="#8b958e"
        /><stop offset="1" stop-color="#505e59" /></linearGradient
      >
      <linearGradient id="{uid}-glass" x2="0" y2="1"
        ><stop stop-color="#182c34" /><stop
          offset=".5"
          stop-color="#536e70"
        /><stop offset="1" stop-color="#132329" /></linearGradient
      >
      <!-- Bounded vertical halos leave a gap at the reference LED spacing. -->
      <filter
        id="{uid}-glow"
        x="-50%"
        y="-20%"
        width="200%"
        height="140%"
        color-interpolation-filters="sRGB"
      >
        <feGaussianBlur stdDeviation="1.2" />
      </filter>
      <filter
        id="{uid}-ring-glow"
        x="-12%"
        y="-60%"
        width="124%"
        height="220%"
        color-interpolation-filters="sRGB"
      >
        <feGaussianBlur stdDeviation="1.25" />
      </filter>
    </defs>
    <g
      id="{uid}-body"
      fill="url(#{uid}-metal)"
      stroke="#56605a"
      stroke-width="1"
    >
      <g id="{uid}-crown" fill="none" stroke="#99574a" stroke-width="1.7"
        ><ellipse cx="130" cy="14" rx="6.5" ry="2.2" /><path
          d="M123.5 14l3 12h7l3-12M126 15l2 11m6-11l-2 11"
        /><ellipse cx="130" cy="21" rx="4.8" ry="1.4" /></g
      >
      <g id="{uid}-antenna"
        ><path d="M127 28h6l1 74h-8z" fill="#c6c7b8" /><path
          d="M127 28h6v26h-6zm0 50h6l1 24h-8z"
          fill="#a9453c"
        /><path d="M126 102h8l6 94h-20z" /><path
          d="M130 103v91"
          stroke="#d6d7c9"
        /></g
      >
      <g id="{uid}-roof"
        ><path d="M114 196h32l4 24h-40z" /><ellipse
          cx="130"
          cy="196"
          rx="46"
          ry="2.5"
        /><path d="M104 220h52l3 25h-58z" /><ellipse
          cx="130"
          cy="220"
          rx="61"
          ry="3"
        /><path
          d="M102 224h56v20h-56z"
        />{#each [108, 120, 140, 152] as x}<ellipse
            cx={x}
            cy="234"
            rx="1.7"
            ry="2.5"
            fill="#283531"
          />{/each}</g
      >
      <g id="{uid}-restaurant"
        ><path d="M66 246h128l-25 44H91z" fill="url(#{uid}-glass)" /><path
          d="M66 246q64-6 128 0M72 254h116M78 266h104M86 280h88M91 290h78"
          fill="none"
          stroke="#17221e"
          stroke-width="3"
        />{#each Array.from({ length: 23 }, (_, i) => i) as i}<path
            d="M{69 + i * 5.55} 247L{93 + i * 3.4} 289"
            stroke="#26312b"
            stroke-width="1.5"
          />{/each}<path d="M91 290h78l-7 9H98z" /></g
      >
      <g id="{uid}-terrace"
        ><ellipse cx="130" cy="298" rx="33" ry="3" /><path
          d="M98 300h64q-17 31-17 58h-30q0-27-17-58z"
        /></g
      >
      <g id="{uid}-shaft"
        ><path d="M115 356h30l18 579H97z" />{#each [470, 640, 790] as y}<path
            d="M{115 - (y - 356) * 0.031} {y}h{30 + (y - 356) * 0.062}"
            stroke="#5a665f"
            stroke-width="1.4"
          />{/each}<path
          d="M122 358l-10 574"
          stroke="#e0e0d0"
          opacity=".35"
          stroke-width="3"
        /></g
      >
      <g id="{uid}-base"
        ><path d="M97 935h66l15 32H82z" /><ellipse
          cx="130"
          cy="969"
          rx="51"
          ry="3"
        /><path d="M89 968l4-15h6l-2 15m66 0l-2-15h6l5 15" fill="#747f73" /></g
      >
    </g>
    <g id="{uid}-lights">
      {#each mapping?.positions || [] as p (p.id)}
        {@const y = p.role === 'beacon' ? 20 : 365 + p.y * 560}
        {@const width = 30 + (y - 356) * 0.062}
        <g
          data-position={p.id}
          onclick={() => select(p)}
          role="button"
          tabindex={technical ? 0 : -1}
          onkeydown={(e) => {
            if (e.key === 'Enter' || e.key === ' ') select(p);
          }}
          aria-label={`${positionName(p)}, LED ${p.ledIndices.join(', ')}`}
        >
          <title>{p.id} · {p.ledIndices.join(', ')}</title>
          {#if p.role === 'separator'}
            {#each p.ledIndices as index, i}
              {@const light = appearance(frame?.pixels?.[index])}
              {@const x = 130 - width / 2 + (width * i) / p.ledIndices.length}
              {@const segmentWidth = width / p.ledIndices.length}
              <g data-led-index={index} data-light={light ? 'on' : 'off'}>
                <rect
                  {x}
                  y={y - 2.6}
                  width={segmentWidth}
                  height="5.2"
                  fill="#152025"
                  stroke="#43514d"
                  stroke-width=".65"
                />
                {#if light}
                  <rect
                    {x}
                    y={y - 2.4}
                    width={segmentWidth}
                    height="4.8"
                    fill={light.color}
                    opacity=".9"
                    filter="url(#{uid}-ring-glow)"
                  />
                  <rect
                    {x}
                    y={y - 2}
                    width={segmentWidth}
                    height="4"
                    fill={light.color}
                  />
                  <rect
                    {x}
                    y={y - 0.5}
                    width={segmentWidth}
                    height="1"
                    fill={light.core}
                  />
                {/if}
              </g>
            {/each}
          {:else}
            <circle
              cx={p.role === 'beacon' ? 130 : 136}
              cy={y}
              r="3.8"
              fill="#142023"
              stroke="#45544e"
              stroke-width=".8"
            />
            {#each p.ledIndices as index, i}
              {@const light = appearance(frame?.pixels?.[index])}
              <g data-led-index={index} data-light={light ? 'on' : 'off'}>
                {#if light}
                  <circle
                    cx={(p.role === 'beacon' ? 130 : 136) + i * 2}
                    cy={y}
                    r="3.6"
                    fill={light.color}
                    opacity=".9"
                    filter="url(#{uid}-glow)"
                  />
                  <circle
                    cx={(p.role === 'beacon' ? 130 : 136) + i * 2}
                    cy={y}
                    r="3.2"
                    fill={light.color}
                  />
                  <circle
                    cx={(p.role === 'beacon' ? 130 : 136) + i * 2}
                    cy={y}
                    r="1.5"
                    fill={light.core}
                  />
                {/if}
              </g>
            {/each}
          {/if}
          {#if technical && p.role !== 'beacon'}<text
              x="182"
              y={y + 2}
              fill="currentColor"
              stroke="none"
              font-size="6">{p.ledIndices.join(',')}</text
            >{/if}
        </g>
      {/each}
    </g>
  </svg>
  {#if selected}<p class="selection">
      {selected.id} · LED {selected.ledIndices.join(', ')}
    </p>{/if}
</div>

{#if technical}
  <div class="ring-detail">
    {#each mapping?.positions.filter((p: any) => p.role === 'separator') || [] as p}
      <p class="muted">
        {positionName(p)} · Draufsicht: 1 vorne, 2–7 umlaufend
      </p>
      <div class="buttons">
        {#each p.ledIndices as index, i}
          <button
            aria-label={`${positionName(p)}, LED ${index}`}
            onclick={() => select({ ...p, ledIndices: [index] })}
            >{i + 1} · LED {index}</button
          >
        {/each}
      </div>
    {/each}
  </div>
{/if}
