<template>
  <div v-if="isVisible" class="modal-overlay">
    <div class="modal-content">
      <button class="close-button" @click="closeFormulations">✖</button>

      <!-- Tela de seleção de lista -->
      <div v-if="!selectedList">
        <div class="header-container">
          <h3>Listas de Formulações</h3>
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
          <button @click="paraMotores" class="btn-stop">⏹ Parar Motores</button>
        </div>

        <div class="formulations-container">
          <div 
            v-for="(formulation, index) in reversedFormulations" 
            :key="index"
            class="formulation-item"
          >
            <div class="formulation-content" @click="editFormulation(formulations.length - 1 - index)">
              {{ formulation.nome }}
            </div>
            <div class="formulation-actions">
              <button @click="enviaFormulation(index)" class="btn-send">⚡ Enviar</button>
              <button @click="deleteFormulation(formulations.length - 1 - index)" class="btn-delete">🗑 Excluir</button>
            </div>
          </div>

          <button class="btn-new-formulation" @click="showForm = true">
            + Nova Formulação
          </button>

          <div class="list-footer">
            <button @click="deleteList" class="btn-delete-list">🗑 Excluir Lista</button>
          </div>
        </div>

        <!-- Modal de nova formulação -->
        <div v-if="showForm" class="formulation-modal">
          <h2>{{ isEditing ? 'Editar' : 'Nova' }} Formulação</h2>
          <input v-model="formulationName" type="text" placeholder="Nome da formulação">
          
          <div class="channel-container" v-for="channel in [1, 2, 3, 4, 5 ,6]" :key="channel">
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
    //const esp32IP = "192.168.1.173";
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
      5: { Mode: 1, DutyCicle: 100, CPM: 1 },
      6: { Mode: 1, DutyCicle: 100, CPM: 1 },
    });
    
    const modeNames = ['OFF', 'ON', 'PWM', 'ALT_PWM', 'ALT','INVERSOR'];

    const loadLists = async () => {
      try {
        const response = await fetch(`http://${esp32IP}/getLists`);
        //const response = await fetch("/api/getLists");
        lists.value = await response.json();
      } catch (error) {
        console.error('Erro ao carregar listas:', error);
      }
    };

    const deleteList = async () => {
       if (!confirm(`Excluir a lista "${selectedList.value}" permanentemente?`)) return;
  
         try {
        const response = await fetch(`http://${esp32IP}/deleteList`
        //const response = await fetch(`/api/deleteList`
        , {
        method: "DELETE",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ listName: selectedList.value})
    });

    if (!response.ok) throw new Error("Falha ao excluir lista");
    
    selectedList.value = null;
    await loadLists();
    alert("Lista excluída com sucesso!");
  } catch (error) {
    console.error("Erro ao excluir lista:", error);
    alert("Erro ao excluir lista!");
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

    const selectList = async (listName) => {
      try {
        const response = await fetch(`http://${esp32IP}/getFormulations?list=${listName}`);
        //const response = await fetch(`/api/getFormulations?list=${listName}`);
        formulations.value = await response.json();
        selectedList.value = listName;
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
    };

    // Corrigir o corpo da requisição
    const response = await fetch(`http://${esp32IP}/saveFormulation`
    //const response = await fetch(`/api/saveFormulation`
    , {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        list: selectedList.value,  // Nome da lista atual
        formulation: formulation,  // Dados da formulação
        isNew: !isEditing.value,   // Indicador se é nova ou edição
        originalIndex: isEditing.value ? currentIndex.value : null
      })
    });

    if (!response.ok) throw new Error("Falha ao salvar formulação");
    
    // Recarrega as formulações atualizadas
    await selectList(selectedList.value);
    showForm.value = false;
    resetForm();
    
  } catch (error) {
    console.error("Erro ao salvar:", error);
    alert("Erro ao salvar formulação!");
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
          const response = await fetch(`http://${esp32IP}/MotorStop`
          //const response = await fetch(`/api/MotorStop`
          , {
          method: "GET",
          headers: {
            "Content-Type": "application/json",
          },
        });

        if (!response.ok) {
          throw new Error('Network response was not ok');
        }
      console.log("Motores Parados!");
      alert("Motores parados!");
    } catch (error) {
        console.error("Error Stopping Motors:", error);
      }
   };

    const deleteFormulation = async (index) => {
  try {
    await fetch(`http://${esp32IP}/deleteFormulation`, {
      method: "DELETE",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ 
        list: selectedList.value,
        index: formulations.value.length - 1 - index // Ajuste para índice original
      })
    });
    await selectList(selectedList.value);
  } catch (error) {
    console.error("Erro ao excluir formulação:", error);
  }
    };

    const enviaFormulation = async (index) => {
  try {
    const response = await fetch(`http://${esp32IP}/enviaFormulation`
    //const response = await fetch(`/api/enviaFormulation`
    , {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ 
        list: selectedList.value,
        index: formulations.value.length - 1 - index // Ajuste para índice original
      })
    });

    if (!response.ok) throw new Error("Falha ao enviar formulação");
    
    alert("Formulação aplicada com sucesso!");
  } catch (error) {
    console.error("Erro ao enviar:", error);
    alert("Erro ao aplicar formulação!");
  }
    };

    
    const reversedFormulations = computed(() => {
  return [...formulations.value].reverse();
    });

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
      enviaFormulation,
      channels,
      reversedFormulations,
      modeNames,
      showForm,
      isEditing,
      loadLists,
      deleteFormulation,
      deleteList,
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


.modal-content {
  background-color: #f5f5f5;
  border-radius: 10px;
  box-shadow: 0 4px 10px rgba(0, 0, 0, 0.1);
  padding: 80px; /* Ajuste o padding se necessário */
  position: relative;
  width: 90%; /* Ajuste conforme necessário (pode ser fixo, como 600px) */
  max-width: 600px; /* Limita a largura máxima */
  height: 70%; /* Ajuste conforme necessário (pode ser fixo, como 400px) */
  max-height: 80%; /* Limita a altura máxima */
  overflow-y: auto; /* Ativa o scroll vertical */
  overflow-x: hidden; /* Evita scroll horizontal */
  animation: fadeIn 0.3s ease-in-out; /* Aplica o fade-in */
}

.list-footer {
  margin-top: 20px;
  border-top: 1px solid #ddd;
  padding-top: 15px;
}

.formulation-item {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 12px;
  margin: 8px 0;
  background: #f8f9fa;
  border-radius: 8px;
}

.formulation-actions {
  display: flex;
  gap: 8px;
}

.modal-overlay {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
  background-color: rgba(0, 0, 0, 0.5); /* Fundo semi-transparente */
  display: flex;
  justify-content: center; /* Centraliza horizontalmente */
  align-items: center; /* Centraliza verticalmente */
  z-index: 1000; /* Garante que o modal esteja acima de outros elementos */
  padding: 10px; /* Garante espaço ao redor caso a tela seja pequena */
}


@keyframes fadeIn {
  from {
    opacity: 0;
    transform: scale(0.9); /* Inicia levemente reduzido */
  }
  to {
    opacity: 1;
    transform: scale(1); /* Retorna ao tamanho original */
  }
}

/* Estilos adicionais permanecem inalterados */

h2 {
  text-align: center;
  color: #333;
  font-family: 'Roboto', sans-serif;
  font-weight: 500;
  margin-bottom: 20px;
}

h3 {
  color: #4CAF50; /* Cor verde para combinar com os botões */
  font-weight: bold;
  font-size: 1.5em; /* Aumenta o tamanho da fonte */
  text-align: center;
  margin-bottom: 1em; /* Espaço abaixo do título */
  padding: 0.5em;
  border-bottom: 2px solid #4CAF50; /* Linha de destaque embaixo do título */
}

ul {
  list-style-type: none; /* Remove as bolinhas padrão da lista */
  padding: 0;
}

li {
  background-color: #f9f9f9; /* Fundo suave para cada item */
  border: 1px solid #ddd;
  border-radius: 5px;
  padding: 1em;
  margin-bottom: 1em; /* Espaço entre os itens */
}

li span {
  display: block;
  margin: 0.5em 0; /* Espaço entre os canais */
}

li button {
  margin: 0.5em 0.5em 0 0; /* Espaçamento entre botões */
  padding: 0.5em 1em;
  border: none;
  border-radius: 4px;
  color: #fff;
  font-weight: bold;
  cursor: pointer;
}

li button:nth-child(1) { /* Estilo para o botão 'Editar' */
  background-color: #4CAF50;
}

li button:nth-child(2) { /* Estilo para o botão 'Excluir' */
  background-color: #f44336;
}

li button:hover {
  opacity: 0.9; /* Efeito de hover */
}

select {
  width: 100%;
  padding: 10px;
  border: 1px solid #ccc;
  border-radius: 5px;
  background-color: #f9f9f9;
  font-family: 'Roboto', sans-serif;
  color: #333;
  appearance: none; /* Remove o estilo padrão do select */
  background-image: url('data:image/svg+xml;charset=UTF-8,%3Csvg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%234CAF50" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"%3E%3Cpolyline points="6 9 12 15 18 9" /%3E%3C/svg%3E'); /* Adiciona uma seta personalizada */
  background-repeat: no-repeat;
  background-position: right 10px center; /* Ajusta a posição da seta */
  background-size: 16px; /* Tamanho da seta */
  transition: border-color 0.3s ease;
}

select:hover, select:focus {
  border-color: #4CAF50; /* Cor da borda ao passar o mouse ou focar */
  outline: none; /* Remove a borda padrão do foco */
}

.slider-container {
  margin: 20px 0;
  text-align: center;
}

label {
  font-weight: bold;
  display: block;
  margin-bottom: 5px;
  font-family: 'Roboto', sans-serif;
  color: #666;
}

input[type="range"], input[type="text"] {
  width: 100%;
  border: 1px solid #ccc;
  border-radius: 5px;
  padding: 8px;
  margin-bottom: 10px;
  transition: border-color 0.3s ease;
}

input[type="range"]:hover, input[type="text"]:focus {
  border-color: #4CAF50;
}

input[type="range"] {
  -webkit-appearance: none;
  appearance: none;
  height: 10px;
  background: #ddd;
  border-radius: 5px;
}

input[type="range"]::-webkit-slider-thumb {
  -webkit-appearance: none;
  appearance: none;
  width: 20px;
  height: 20px;
  border-radius: 50%;
  background: #4CAF50;
  cursor: pointer;
  transition: background-color 0.3s ease;
}

input[type="range"]::-webkit-slider-thumb:hover {
  background-color: #45a049;
}

button {
  width: 100%;
  padding: 12px;
  background-color: #4CAF50;
  color: white;
  border: none;
  border-radius: 5px;
  cursor: pointer;
  transition: background-color 0.3s ease;
  font-size: 16px;
  font-family: 'Roboto', sans-serif;
  margin-top: 20px;
}

button:hover {
  background-color: #45a049;
}

.close-button {
  background: none;
  border: none;
  font-size: 20px;
  color: #000;
  cursor: pointer;
  position: absolute;
  top: 0px;
  right: 10px;
  width: 30px;
  height: 30px;
  padding: 0;
  line-height: 1;
}

.close-button:hover {
  color: #ff0000;
  background-color: #000000;
}

.btn-stop {
  background-color: #ff0000 !important; /* Vermelho intenso */
  padding: 16px 24px !important; /* Maior que os outros botões */
  font-size: 18px !important; /* Tamanho de fonte maior */
  font-weight: bold !important;
  margin-top: 30px !important; /* Espaçamento maior acima do botão */
  box-shadow: 0 2px 4px rgba(0,0,0,0.2); /* Sombra para destaque */
  width: auto !important; /* Largura automática para diferenciar */
  min-width: 200px; /* Largura mínima para melhor visualização */
  display: block; /* Para centralizar */
  margin-left: auto;
  margin-right: auto;
  transition: all 0.3s ease;
}

.btn-stop:hover {
  background-color: #cc0000 !important; /* Tom mais escuro no hover */
  transform: scale(1.05); /* Efeito de zoom suave */
  box-shadow: 0 4px 8px rgba(0,0,0,0.3);
}

.btn-formulation {
  display: block;
  width: 100%;
  padding: 12px;
  margin: 8px 0;
  background: #f0f0f0;
  border: 2px solid #4CAF50;
  border-radius: 8px;
  text-align: left;
  cursor: pointer;
  transition: all 0.3s ease;
}

.btn-formulation:hover {
  background: #e0ffe0;
  box-shadow: 0 2px 8px rgba(0,0,0,0.1);
  transform: translateY(-2px);
}

.formulation-actions {
  margin-top: 8px;
  display: flex;
  gap: 8px;
}

</style>
