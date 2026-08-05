<template>
  <div v-if="isVisible" class="modal-overlay">
    <div class="modal-content">
      <h2>Calibração</h2>

      <div class="channel-select" v-if="!channelLocked">
        <label for="channel-select">Selecionar Canal:</label>
        <select v-model="selectedChannel" id="channel-select" class="select-input">
          <option v-for="channel in channels" :key="channel.id" :value="channel.id">
            {{ channel.name }}
          </option>
        </select>
      </div>

      <div v-if="!isTesting && !channelLocked" >
  <label>
    <input type="checkbox" v-model="InversorState" />
     É Inversor?
  </label>
 </div>

 <div v-if="InversorState && !isTesting && !channelLocked">
    <label>
      <input type="checkbox" v-model="RampaState" />
      É Rampa?
    </label>
  </div>



      <div class="input-group" v-if="!isTesting">
        <label for="duty">Duty:</label>
        <input type="number" id="duty" v-model="duty" class="input-field" min="1" max="100" placeholder=" Ciclo de trabalho do PWM" @input="validateDuty" />
        <label for="CPM">CPM</label>
        <input type="number" id="CPM" v-model="CPM" class="input-field" min="1" max="60" placeholder="Ciclos por Minuto" @input="validateCPM"/>
      </div>

      <div v-if="isTesting" class="loading">
        <img src="/spinner.gif" alt="Carregando..." class="spinner" />
        <p>Testando PWM, aguarde...</p>
      </div>

      <div v-if="showResults">
        <div class="input-group">
          <label for="peso-alvo">Peso Alvo:</label>
          <input type="number" id="peso-alvo" v-model="pesoAlvo" class="input-field" />
        </div>
        <div class="input-group">
          <label for="peso-lido">Peso Lido:</label>
          <input type="number" id="peso-lido" v-model="pesoLido" class="input-field" />
        </div>
           <div class="result" v-if="suggestedDuty > 0">
               <p>Duty Cycle Sugerido: {{ suggestedDuty.toFixed(2) }}%</p>
               <button @click="startTest"  class="save-button" >Retestar</button>
              </div>
      </div>

      <div class="button-group">
        <button v-if="!isTesting && !showResults" @click="startTest" class="save-button">
          Testar
        </button>
        <button v-if="showResults" @click="calculateSuggestedDuty" class="save-button">
          OK
        </button>
        <button @click="$emit('close')" class="close-button">Fechar</button>
      </div>
    </div>
  </div>
</template>


<script>
//const esp32IP = "192.168.1.173";
const esp32IP = "192.168.18.174"; // Constante do IP adicionada
export default {
  name: "Calibracao",
  props: {
    isVisible: Boolean,
  },
  data() {
    return {
      channels: [
        { id: 1, name: "Canal 1" },
        { id: 2, name: "Canal 2" },
        { id: 3, name: "Canal 3" },
        { id: 4, name: "Canal 4" },
      ],
      selectedChannel: 1,
      pesoAlvo: 0,
      pesoLido: 0,
      isTesting: false,
      InversorState: false,
      showResults: false,
      suggestedDuty: 0,
    };
  },
    computed: {
    isRampa() {
      return this.InversorState ? this.RampaState : null;
    },
  },
 methods: {

  validateDuty() {
    if (this.duty < 1) this.duty = 1;
    if (this.duty > 100) this.duty = 100;
  },
  validateCPM() {
    if (this.CPM < 1) this.CPM = 1;
    if (this.CPM > 60) this.CPM = 60;
  },

  async startTest() {
    this.isTesting = true;
    this.channelLocked = true;

    try {
      await fetch(`http://${esp32IP}/calibration`, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
        },
        body: JSON.stringify({
          channel: this.selectedChannel,
          duty: this.duty,
          CPM: this.CPM,
          InversorState: this.InversorState,
          RampaState: this.RampaState
        }),
      });

       const timeoutDuration = this.RampaState ? 10000 : 125000;

      // Espera 2 minutos e 5 segundos antes de exibir os inputs
      setTimeout(() => {
        this.isTesting = false;
        this.showResults = true;
      }, timeoutDuration); // 2 minutos e 5 segundos (em ms)
    } catch (error) {
      console.error("Erro ao testar PWM:", error);
      this.isTesting = false;
    }
  },
  calculateSuggestedDuty() {
    if (this.pesoAlvo > 0 && this.pesoLido > 0) {
      // Calcula o Duty Cycle sugerido
      this.suggestedDuty = (this.duty * this.pesoAlvo) / this.pesoLido;
      this.duty = this.suggestedDuty;
    } else {
      alert("Por favor, insira valores válidos para Peso Alvo e Peso Lido.");
    }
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
  padding: 20px;
  border-radius: 10px;
  width: 90%;
  max-width: 400px;
  box-shadow: 0 4px 8px rgba(0, 0, 0, 0.3);
  text-align: center;
  animation: fadeIn 0.3s ease-in-out;
}

h2 {
  margin-bottom: 20px;
  color: #333;
  font-size: 1.8em;
}

.channel-select,
.input-group {
  display: flex;
  flex-direction: column;
  align-items: flex-start;
  margin-bottom: 15px;
}

label {
  font-size: 1em;
  color: #555;
  margin-bottom: 5px;
}

.select-input,
.input-field {
  padding: 10px;
  border: 1px solid #ccc;
  border-radius: 5px;
  width: 100%;
  font-size: 1em;
  box-sizing: border-box;
}

.button-group {
  display: flex;
  justify-content: space-between;
  margin-top: 20px;
}

.save-button,
.close-button {
  padding: 10px 20px;
  border: none;
  border-radius: 5px;
  font-size: 1em;
  cursor: pointer;
  transition: all 0.3s ease;
  flex: 1;
  margin: 0 5px;
}

.save-button {
  background-color: #4caf50;
  color: #fff;
}

.save-button:hover {
  background-color: #45a049;
}

.close-button {
  background-color: #f44336;
  color: #fff;
}

.close-button:hover {
  background-color: #e53935;
}

.loading {
  display: flex;
  flex-direction: column;
  align-items: center;
  margin-top: 20px;
}

.spinner {
  width: 50px;
  height: 50px;
  margin-bottom: 10px;
}

.result {
  margin-top: 10px;
  color: #333;
  font-weight: bold;
}

.result p {
  font-size: 1.1em;
  margin: 5px 0;
}

@keyframes fadeIn {
  from {
    opacity: 0;
    transform: scale(0.9);
  }
  to {
    opacity: 1;
    transform: scale(1);
  }
}

/* Responsividade */
@media (max-width: 600px) {
  .modal-content {
    padding: 15px;
    width: 95%;
  }

  h2 {
    font-size: 1.5em;
  }

  .save-button,
  .close-button {
    font-size: 0.9em;
    padding: 8px 15px;
  }

  .spinner {
    width: 40px;
    height: 40px;
  }
}
</style>
