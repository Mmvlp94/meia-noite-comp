# Meia Noite Comp (VST3)

Compressor limpo da Meia Noite Produções: Threshold, Ratio, Knee, Attack, Release, Output e Auto Makeup, com medidores de entrada, redução de ganho e saída. Detecção estéreo linkada, sem latência.

Parte da coleção de plugins Meia Noite, com o kit visual MNKit (pasta `MNKit`).

## Baixar

https://github.com/Mmvlp94/meia-noite-comp/releases/latest/download/MeiaNoiteComp-VST3-Windows.zip

## Instalar (Windows)

1. Extraia o zip. Dentro dele está a pasta `Meia Noite Comp.vst3`.
2. Copie essa pasta inteira para `C:\Program Files\Common Files\VST3`.
3. Na DAW, reescaneie os plugins. Ele aparece como efeito de dinâmica, em "Meia Noite Producoes".

## Dicas

- Duplo clique: Threshold volta para -18 dB, Ratio para 4:1, Output para 0 dB.
- Auto Makeup repõe metade da redução que um sinal em 0 dBFS sofreria. Para comparar com o som original no mesmo volume, desligue e ajuste o Output.

## Observações

- Este projeto usa o JUCE com licença AGPLv3, por isso o repositório precisa ser público. Para vender o plugin ou fechar o código, é preciso uma licença paga do JUCE.
- O plugin já inclui o runtime do Visual C++, então não precisa instalar nada extra no PC.
