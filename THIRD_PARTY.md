# Componentes de terceiros

A licença MIT principal cobre o código original do Pixel OS. Os componentes abaixo têm seus próprios avisos; seus nomes não indicam endosso ao projeto.

| Componente | Como é usado/publicado aqui | Aviso/origem |
|---|---|---|
| Cabeçalhos DRM UAPI do Linux v5.4 | Fontes de cabeçalho vendorizadas | Avisos preservados em `src/include/drm`; ver `ORIGEM.txt` |
| AOSP mkbootimg/unpack_bootimg e helper GKI | Scripts vendorizados | Apache-2.0, avisos nos arquivos; [licença](licenses/Apache-2.0.txt) |
| AOSP avbtool | Script vendorizado | MIT, aviso completo no arquivo |
| Manrope | Fonte e atlas gerado da UI suave | SIL Open Font License; `third_party/manrope/OFL.txt` |
| Linux, BusyBox, musl, OpenSSL, FreeType, wpa_supplicant, iw, curl, Dillo, Xvfb e dependências | Integração e manifestos; pacotes baixados localmente | Licenças dos respectivos projetos/pacotes; binários não estão neste Git |
| Samsung: kernel compilado, DTB/DTBO, módulos e firmware de periféricos | Entradas locais específicas do dispositivo | Não redistribuídos; obtenha a base correta e seus avisos de origem |

A proveniência dos scripts AOSP está em `tools/aosp/provenance.json`. Os hashes são dos arquivos usados no laboratório, e o conteúdo vendorizado fica fixado pelo histórico deste repositório. Os manifestos Alpine registram URLs, versões e hashes observados; não são certificados de autoria nem uma promessa de que mirrors conservarão todas as versões indefinidamente.

Para gerar outro atlas de Manrope, use `tools/generate_font.py`. Preserve a licença da fonte. Para distribuir um produto com dependências ou imagens próprias, verifique os avisos e as condições de cada componente; uma imagem do aparelho não passa a ser MIT por conter nossa GUI.
