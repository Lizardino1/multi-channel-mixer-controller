<template>
  <div v-if="isVisible" class="modal-overlay">
    <div class="modal-content">
      <h2>Retoma Produção / Reboot</h2>
      
      <div class="slider-container">
        <input
          type="range"
          min="0"
          max="1"
          step="1"
          v-model.number="rebootValue"
          class="slider"
        />
        <div class="slider-labels">
          <span>Desativado</span>
          <span>Ativado</span>
        </div>
      </div>
      
      <p>Estado: {{ rebootValue === 1 ? 'Ativado' : 'Desativado' }}</p>
      
      <div class="button-group">
        <button @click="confirmReboot" class="confirm-button">Confirmar</button>
        <button @click="$emit('close')" class="close-button">Fechar</button>
      </div>
    </div>
  </div>
</template>

<script>
//const esp32IP = "192.168.1.173";
const esp32IP = "192.168.18.174"; // Constante do IP adicionada
//const esp32IP = "192.168.18.174";
export default {
  name: "RebootModal",
  props: {
    isVisible: {
      type: Boolean,
      default: false,
    },
  },
  data() {
    return {
      rebootValue: 0, // 0 = Desativado, 1 = Ativado
    };
  },
  methods: {
    confirmReboot() {
      // Envia o status da configuração para o backend na rota /configCreate
      fetch(`http://${esp32IP}/configCreate`, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
        },
        body: JSON.stringify({ lastSent: this.rebootValue === 1 })
      })
      
      .then(response => response.json())
      .then(data => {
        alert("Configuração atualizada!s")
        console.log("Configuração atualizada:", data);
        // Emite o valor para o componente pai, se necessário
        this.$emit("update-reboot", this.rebootValue);
      })
      .catch(err => {
        console.error("Erro ao atualizar a configuração:", err);
      }
      );
    },
  },
};
</script>

<style scoped>
.modal-overlay {
  position: fixed;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  background: rgba(0, 0, 0, 0.6);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 1000;
}

.modal-content {
  background: #fff;
  padding: 20px 25px;
  border-radius: 8px;
  width: 320px;
  text-align: center;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.25);
}

h2 {
  margin-bottom: 15px;
  color: #333;
}

.slider-container {
  margin: 20px 0;
}

.slider {
  -webkit-appearance: none;
  appearance: none;
  width: 100%;
  height: 8px;
  background: #ddd;
  border-radius: 5px;
  outline: none;
  transition: background 0.3s;
}

.slider::-webkit-slider-thumb {
  -webkit-appearance: none;
  appearance: none;
  width: 20px;
  height: 20px;
  border-radius: 50%;
  background: #4caf50;
  border: 2px solid #fff;
  box-shadow: 0 0 4px rgba(0, 0, 0, 0.3);
  cursor: pointer;
  transition: background 0.3s, transform 0.3s;
}

.slider::-webkit-slider-thumb:hover {
  background: #43a047;
  transform: scale(1.1);
}

.slider::-moz-range-thumb {
  width: 20px;
  height: 20px;
  border-radius: 50%;
  background: #4caf50;
  border: 2px solid #fff;
  box-shadow: 0 0 4px rgba(0, 0, 0, 0.3);
  cursor: pointer;
  transition: background 0.3s, transform 0.3s;
}

.slider::-moz-range-thumb:hover {
  background: #43a047;
  transform: scale(1.1);
}

.slider-labels {
  display: flex;
  justify-content: space-between;
  margin-top: 8px;
  font-size: 0.9em;
  color: #555;
}

.button-group {
  display: flex;
  justify-content: space-around;
  margin-top: 25px;
}

.confirm-button,
.close-button {
  padding: 10px 20px;
  border: none;
  border-radius: 4px;
  font-size: 0.95em;
  cursor: pointer;
  transition: background 0.3s;
}

.confirm-button {
  background: #4caf50;
  color: #fff;
}

.confirm-button:hover {
  background: #43a047;
}

.close-button {
  background: #f44336;
  color: #fff;
}

.close-button:hover {
  background: #e53935;
}
</style>
