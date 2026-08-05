<template>
  <div v-if="isVisible" class="modal-overlay">
    <div class="modal-content">
      <button class="close-button" @click="closeFormulations">✖</button>

      <!-- Tela de seleção de lista -->
      <div v-if="!selectedList">
        <div class="header-container">
          <h3>Listas de Formulações</h3>
          <button @click="paraMotores" class="btn-stop">⏹ Parar Motores</button>
        </div>

        <div class="lists-container">
          <button
            v-for="(list, index) in lists"
            :key="index"
            @click="selectList(list)"
            class="btn-list"
          >
            {{ list }}
          </button>
          <button class="btn-new-list" @click="createNewList">
            + Nova Lista
          </button>
        </div>
      </div>

      <!-- Tela de formulações dentro da lista -->
      <div v-else>
        <div class="list-header">
          <button @click="selectedList = null" class="btn-back">← Voltar</button>
          <h3>{{ selectedList }}</h3>
        </div>

        <div class="formulations-container">
          <button 
            v-for="(formulation, index) in formulations" 
            :key="index"
            @click="editFormulation(index)"
            class="btn-formulation"
          >
            {{ formulation.nome }}
          </button>
          <button class="btn-new-formulation" @click="showForm = true">
            + Nova Formulação
          </button>
        </div>

        <!-- Modal de nova formulação -->
        <div v-if="showForm" class="formulation-modal">
          <h2>{{ isEditing ? 'Editar' : 'Nova' }} Formulação</h2>
          <input v-model="formulationName" type="text" placeholder="Nome da formulação">
          
          <div class="channel-container" v-for="channel in [1, 2, 3, 4]" :key="channel">
            <h3>Canal {{ channel }}</h3>

            <div class="slider-container">
              <label :for="'led-mode-' + channel">Modo</label>
              <input type="range" :id="'led-mode-' + channel" 
                     v-model.number="channels[channel].Mode" 
                     min="1" max="6" step="1">
              <span>{{ modeNames[channels[channel].Mode - 1] }}</span>
            </div>

            <div class="slider-container" v-if="[3, 4, 6].includes(channels[channel].Mode)">
              <label :for="'led-brightness-' + channel">Duty%</label>
              <input type="range" :id="'led-brightness-' + channel" 
                     v-model="channels[channel].DutyCicle" 
                     min="0" max="100" step="1">
              <span>{{ channels[channel].DutyCicle }}%</span>
            </div>

            <div class="slider-container" v-if="[4, 5].includes(channels[channel].Mode)">
              <label :for="'led-ton-' + channel">Ciclos por Minuto</label>
              <input type="range" :id="'led-ton-' + channel" 
                     v-model="channels[channel].CPM" 
                     min="1" max="60" step="0.5">
              <span>{{ channels[channel].CPM }}</span>
            </div>
          </div>

          <div class="form-actions">
            <button @click="saveFormulation" class="btn-save">
              {{ isEditing ? 'Salvar' : 'Criar' }}
            </button>
            <button @click="cancelForm" class="btn-cancel">Cancelar</button>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script>
import { ref, reactive, onMounted, computed, watch } from 'vue';

export default {
  name: 'Formulations',
  props: {
    isVisible: {
      type: Boolean,
      required: true,
      default: false
    }
  },
  setup(props, { emit }) {
    const esp32IP = "192.168.18.174";
    //const esp32IP = "192.168.0.170";
    const lists = ref([]);
    const selectedList = ref(null);
    const formulations = ref([]);
    const formulationName = ref('Nova Formulação');
    const showForm = ref(false);
    const isEditing = ref(false);
    const currentIndex = ref(null);
    
    const channels = reactive({
      1: { Mode: 1, DutyCicle: 100, CPM: 1 },
      2: { Mode: 1, DutyCicle: 100, CPM: 1 },
      3: { Mode: 1, DutyCicle: 100, CPM: 1 },
      4: { Mode: 1, DutyCicle: 100, CPM: 1 },
    });
    
    const modeNames = ['OFF', 'ON', 'PWM', 'ALT_PWM', 'ALT','INVERSOR'];

    const loadLists = async () => {
      try {
        const response = await fetch(`http://${esp32IP}/getLists`);
        lists.value = await response.json();
      } catch (error) {
        console.error('Erro ao carregar listas:', error);
      }
    };

    const createNewList = async () => {
      const listName = prompt('Digite o nome da nova lista:');
      if (!listName) return;

      try {
        await fetch(`http://${esp32IP}/createList`, {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({ name: listName })
        });
        await loadLists();
      } catch (error) {
        console.error('Erro ao criar lista:', error);
      }
    };

    const selectList = async (list) => {
      try {
        const response = await fetch(`http://${esp32IP}/getFormulations?list=${list}`);
        formulations.value = await response.json();
        selectedList.value = list;
      } catch (error) {
        console.error('Erro ao carregar formulações:', error);
      }
    };

    const editFormulation = (index) => {
      const formulation = formulations.value[index];
      formulationName.value = formulation.nome;
      Object.keys(channels).forEach(channel => {
        channels[channel].Mode = formulation.channels[channel].Mode;
        channels[channel].DutyCicle = formulation.channels[channel].DutyCicle;
        channels[channel].CPM = formulation.channels[channel].CPM;
      });
      isEditing.value = true;
      currentIndex.value = index;
      showForm.value = true;
    };

    const saveFormulation = async () => {
      try {
        const formulation = {
          nome: formulationName.value,
          channels: JSON.parse(JSON.stringify(channels)),
          lastSent: false,
          timestamp: new Date().getTime()
        };

        const response = await fetch(`http://${esp32IP}/saveFormulation`, {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({
            list: selectedList.value,
            formulation,
            isNew: !isEditing.value,
            originalIndex: currentIndex.value
          })
        });

        await selectList(selectedList.value);
        showForm.value = false;
        isEditing.value = false;
        currentIndex.value = null;
      } catch (error) {
        console.error("Erro ao salvar:", error);
      }
    };

    const cancelForm = () => {
      showForm.value = false;
      resetForm();
    };

    const resetForm = () => {
      formulationName.value = 'Nova Formulação';
      Object.keys(channels).forEach(channel => {
        channels[channel] = { Mode: 1, DutyCicle: 100, CPM: 1 };
      });
      isEditing.value = false;
      currentIndex.value = null;
    };

    const closeFormulations = () => {
      emit('close');
      resetForm();
      selectedList.value = null;
      showForm.value = false;
    };

    const paraMotores = async () => {
      try {
        const response = await fetch(`http://${esp32IP}/stopMotors`, {
          method: "POST",
        });
        if (!response.ok) throw new Error("Falha ao parar motores");
        alert("Motores parados com sucesso!");
      } catch (error) {
        console.error("Erro ao parar motores:", error);
        alert("Erro ao parar motores");
      }
    };

    onMounted(async () => {
      await loadLists();
    });

    watch(() => props.isVisible, async (newVal) => {
      if (newVal) {
        await loadLists();
      }
    });

    return {
      lists,
      selectedList,
      formulations,
      formulationName,
      channels,
      modeNames,
      showForm,
      isEditing,
      loadLists,
      createNewList,
      selectList,
      editFormulation,
      saveFormulation,
      cancelForm,
      closeFormulations,
      paraMotores
    };
  },
};
</script>

<style scoped>
/* Manter o mesmo CSS fornecido */
</style>