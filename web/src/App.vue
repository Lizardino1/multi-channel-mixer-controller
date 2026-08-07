<template>
  <main class="shell">
    <header class="header">
      <div>
        <p class="eyebrow">MULTI-CHANNEL MIXER</p>
        <h1>Controlador de Processo</h1>
      </div>
      <div class="connection" :class="statusClass">
        <span class="dot"></span>
        {{ connectionLabel }}
      </div>
    </header>

    <section class="grid">
      <article class="card status-card">
        <div class="card-title">
          <h2>Estado</h2>
          <button class="ghost" @click="refreshStatus" :disabled="busy">Atualizar</button>
        </div>
        <div class="status-grid">
          <div><span>Processo</span><strong>{{ status.state || 'OFFLINE' }}</strong></div>
          <div><span>Receita</span><strong>#{{ status.recipe_id || 0 }}</strong></div>
          <div><span>Tempo</span><strong>{{ elapsedSeconds }} s</strong></div>
          <div><span>Falha</span><strong>{{ status.fault || 0 }}</strong></div>
        </div>
      </article>

      <article class="card recipe-card">
        <div class="card-title">
          <div>
            <p class="eyebrow">RECEITA</p>
            <h2>Setpoints</h2>
          </div>
          <div class="recipe-meta">
            <label>
              ID
              <input v-model.number="recipeId" type="number" min="1" max="4294967295" />
            </label>
            <label>
              Duração (s)
              <input v-model.number="durationSeconds" type="number" min="1" max="86400" />
            </label>
          </div>
        </div>

        <div class="channels">
          <label v-for="(value, index) in channels" :key="index" class="channel">
            <span>Canal {{ index + 1 }}</span>
            <div class="channel-value">
              <input v-model.number="channels[index]" type="number" min="0" max="100" step="0.1" />
              <b>%</b>
            </div>
          </label>
        </div>

        <div class="actions">
          <button class="primary" @click="loadRecipe" :disabled="busy || isActive">Carregar receita</button>
          <button @click="startBatch" :disabled="busy || status.state !== 'READY'">Iniciar</button>
          <button @click="pauseBatch" :disabled="busy || status.state !== 'RUNNING'">Pausar</button>
          <button @click="resumeBatch" :disabled="busy || status.state !== 'PAUSED'">Retomar</button>
          <button class="danger" @click="abortBatch" :disabled="busy || !canAbort">Abortar</button>
        </div>
      </article>
    </section>

    <p class="message" :class="{ error: messageIsError }">{{ message }}</p>

    <footer>
      ESP32 = conectividade/interface. STM32 = autoridade do processo. UART TTL 3,3 V.
    </footer>
  </main>
</template>

<script>
const apiBase = process.env.VUE_APP_API_BASE || '';

export default {
  name: 'App',
  data() {
    return {
      recipeId: 1,
      durationSeconds: 60,
      channels: [50, 50, 50, 50, 0, 0],
      status: {},
      online: false,
      busy: false,
      message: 'Pronto.',
      messageIsError: false,
      pollTimer: null,
    };
  },
  computed: {
    elapsedSeconds() {
      return Math.floor((this.status.elapsed_ms || 0) / 1000);
    },
    connectionLabel() {
      return this.online ? 'Controlador online' : 'Controlador offline';
    },
    statusClass() {
      return this.online ? 'online' : 'offline';
    },
    isActive() {
      return ['RUNNING', 'PAUSED'].includes(this.status.state);
    },
    canAbort() {
      return ['READY', 'RUNNING', 'PAUSED', 'COMPLETE'].includes(this.status.state);
    },
  },
  mounted() {
    this.refreshStatus();
    this.pollTimer = window.setInterval(this.refreshStatus, 1000);
  },
  beforeUnmount() {
    window.clearInterval(this.pollTimer);
  },
  methods: {
    async request(path, options = {}) {
      const response = await fetch(`${apiBase}${path}`, options);
      const payload = await response.json();
      if (!response.ok || payload.ok === false) {
        const detail = payload.error || `HTTP ${response.status}`;
        throw new Error(detail);
      }
      return payload;
    },
    setMessage(text, isError = false) {
      this.message = text;
      this.messageIsError = isError;
    },
    async refreshStatus() {
      try {
        const data = await this.request('/api/status');
        this.status = data;
        this.online = true;
      } catch (error) {
        this.online = false;
        this.status = {};
      }
    },
    recipeQuery() {
      const params = new URLSearchParams({
        id: String(this.recipeId),
        duration_ms: String(Math.round(this.durationSeconds * 1000)),
      });
      this.channels.forEach((value, index) => {
        const bounded = Math.min(100, Math.max(0, Number(value) || 0));
        params.set(`ch${index + 1}`, String(Math.round(bounded * 10)));
      });
      return params.toString();
    },
    async runAction(label, action) {
      this.busy = true;
      try {
        await action();
        this.setMessage(`${label}: OK`);
        await this.refreshStatus();
      } catch (error) {
        this.setMessage(`${label}: ${error.message}`, true);
      } finally {
        this.busy = false;
      }
    },
    loadRecipe() {
      return this.runAction('Carregar receita', () =>
        this.request(`/api/recipe?${this.recipeQuery()}`, { method: 'POST' })
      );
    },
    startBatch() {
      return this.runAction('Iniciar lote', () =>
        this.request(`/api/batch/start?id=${encodeURIComponent(this.recipeId)}`, { method: 'POST' })
      );
    },
    pauseBatch() {
      return this.runAction('Pausar lote', () =>
        this.request('/api/batch/pause', { method: 'POST' })
      );
    },
    resumeBatch() {
      return this.runAction('Retomar lote', () =>
        this.request('/api/batch/resume', { method: 'POST' })
      );
    },
    abortBatch() {
      return this.runAction('Abortar lote', () =>
        this.request('/api/batch/abort', { method: 'POST' })
      );
    },
  },
};
</script>

<style>
:root {
  color-scheme: dark;
  font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
  background: #0b0f14;
  color: #ecf2f8;
}
* { box-sizing: border-box; }
body { margin: 0; min-width: 320px; min-height: 100vh; background: radial-gradient(circle at top, #192330 0, #0b0f14 48%); }
button, input { font: inherit; }
button {
  border: 1px solid #344254;
  border-radius: 10px;
  background: #1a2430;
  color: #eef5fb;
  padding: 11px 15px;
  cursor: pointer;
  transition: transform .15s ease, opacity .15s ease, background .15s ease;
}
button:hover:not(:disabled) { transform: translateY(-1px); background: #233142; }
button:disabled { opacity: .35; cursor: not-allowed; }
button.primary { background: #1f6f5f; border-color: #2d927f; }
button.danger { background: #5c2529; border-color: #9b4248; }
button.ghost { background: transparent; padding: 8px 11px; }
.shell { width: min(1120px, calc(100% - 32px)); margin: 0 auto; padding: 32px 0 22px; }
.header { display: flex; align-items: center; justify-content: space-between; gap: 20px; margin-bottom: 24px; }
h1 { margin: 5px 0 0; font-size: clamp(1.65rem, 3vw, 2.45rem); }
h2 { margin: 0; font-size: 1.1rem; }
.eyebrow { margin: 0; font-size: .72rem; font-weight: 800; letter-spacing: .16em; color: #8191a4; }
.connection { display: flex; align-items: center; gap: 9px; padding: 9px 12px; border: 1px solid #2c3949; border-radius: 999px; font-size: .86rem; }
.dot { width: 9px; height: 9px; border-radius: 50%; background: #7e8792; }
.connection.online .dot { background: #4bd39a; box-shadow: 0 0 12px #4bd39a80; }
.connection.offline .dot { background: #ed6670; }
.grid { display: grid; gap: 18px; }
.card { border: 1px solid #263241; background: #111821e8; border-radius: 16px; padding: 20px; box-shadow: 0 18px 45px #0000002b; }
.card-title { display: flex; justify-content: space-between; align-items: center; gap: 18px; margin-bottom: 18px; }
.status-grid { display: grid; grid-template-columns: repeat(4, 1fr); gap: 10px; }
.status-grid div { background: #0c1219; border: 1px solid #202c39; border-radius: 12px; padding: 14px; }
.status-grid span { display: block; color: #7e8da0; font-size: .75rem; margin-bottom: 6px; }
.status-grid strong { font-size: 1rem; }
.recipe-meta { display: flex; gap: 10px; }
.recipe-meta label, .channel { color: #8d9bae; font-size: .75rem; }
.recipe-meta input, .channel input {
  width: 120px;
  display: block;
  margin-top: 6px;
  background: #0a1016;
  border: 1px solid #2a3746;
  color: #f2f7fb;
  border-radius: 9px;
  padding: 10px;
}
.channels { display: grid; grid-template-columns: repeat(3, 1fr); gap: 12px; }
.channel { border: 1px solid #263241; border-radius: 12px; padding: 13px; }
.channel-value { display: flex; align-items: center; gap: 8px; }
.channel input { width: 100%; font-size: 1.05rem; }
.channel b { color: #7f90a4; font-size: .9rem; }
.actions { display: flex; flex-wrap: wrap; gap: 10px; margin-top: 18px; }
.message { min-height: 24px; color: #8ad4b7; margin: 14px 2px; }
.message.error { color: #ff8d95; }
footer { color: #647386; font-size: .78rem; border-top: 1px solid #202a36; padding-top: 16px; }
@media (max-width: 720px) {
  .header, .card-title { align-items: flex-start; flex-direction: column; }
  .status-grid { grid-template-columns: repeat(2, 1fr); }
  .channels { grid-template-columns: repeat(2, 1fr); }
  .recipe-meta { width: 100%; }
  .recipe-meta label { flex: 1; }
  .recipe-meta input { width: 100%; }
}
@media (max-width: 460px) {
  .status-grid, .channels { grid-template-columns: 1fr; }
}
</style>
