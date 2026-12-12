// Bóveda · Transferir — la página que sirve el T-Deck.
// - El código de la sesión solo vive en esta variable (nada en cookies ni en el almacenamiento del navegador):
//   al recargar la página hay que volver a entrar.
// - Todo lo que llega del T-Deck se pinta con textContent (nunca como HTML).
// - Peticiones sin caché, sin cookies y sin Referer.
"use strict";
(function () {
  var token = null;          // código de la sesión (32 cifras hexadecimales)
  var sesionMs = 300000;     // 5 min sin uso: la sesión se cierra (el T-Deck manda)
  var caducaEn = 0;
  var ultimoAviso = 0;       // escribir también es «usar»: se avisa al T-Deck como mucho cada minuto
  var maxArchivo = 65536, maxCsv = 524288;
  var editando = null;       // {tipo: "nota"|"clave", id, original}
  var sitios = [];           // la lista de contraseñas (sin las contraseñas)
  var grupo = -1;            // el grupo que se ve: 0 = Mías, 1 = Google (CSV); -1 = aún sin elegir
  var cuentas = { mias: 0, google: 0 };
  var archivos = [];
  var grabaciones = [];
  var audioUrl = null;       // la grabación que suena en la página (se suelta al cambiar de pestaña o salir)

  function $(id) { return document.getElementById(id); }
  function el(tag, clase, texto) {
    var e = document.createElement(tag);
    if (clase) e.className = clase;
    if (texto !== undefined && texto !== null) e.textContent = String(texto);
    return e;
  }
  function msg(id, texto, tipo) {
    var m = $(id);
    m.textContent = texto || "";
    m.className = "msg" + (tipo ? " " + tipo : "");
  }

  // --- Peticiones -------------------------------------------------------------------------------------
  function ErrorSesion() {}
  async function pedir(metodo, ruta, cuerpo, tipo) {
    var op = { method: metodo, cache: "no-store", credentials: "omit", referrerPolicy: "no-referrer", headers: {} };
    if (token) op.headers["Authorization"] = "Bearer " + token;
    if (cuerpo !== undefined) {
      op.body = cuerpo;
      op.headers["Content-Type"] = tipo || "application/json";
    }
    var r;
    try {
      r = await fetch(ruta, op);
    } catch (e) {
      throw new Error("No hay conexión con el T-Deck. ¿Sigue encendido Transferir y el móvil conectado a su Wi-Fi?");
    }
    if (token) caducaEn = Date.now() + sesionMs;
    if (r.status === 401 && ruta !== "/api/entrar") {
      salirSinSesion("La sesión se ha cerrado (5 min sin usarla, o el T-Deck se ha bloqueado). Vuelve a entrar.");
      throw new ErrorSesion();
    }
    return r;
  }
  async function leer(r) {
    try { return await r.json(); } catch (e) { return {}; }
  }
  async function api(metodo, ruta, datos) {
    var r = await pedir(metodo, ruta, datos === undefined ? undefined : JSON.stringify(datos));
    var j = await leer(r);
    if (!r.ok) throw new Error(j.error || ("Error " + r.status + " del T-Deck."));
    return j;
  }
  function fallo(e, donde) {
    if (e instanceof ErrorSesion) return;
    msg(donde || "msg", e.message || String(e), "mal");
  }

  // --- Entrar y salir -------------------------------------------------------------------------------------
  async function entrar(datos) {
    msg("msg-entrar", "Comprobando…");
    $("entrar").disabled = true;
    try {
      var r = await pedir("POST", "/api/entrar", JSON.stringify(datos));
      var j = await leer(r);
      if (r.ok && j.token) {
        token = j.token;
        sesionMs = (j.sesion_s || 300) * 1000;
        caducaEn = Date.now() + sesionMs;
        $("clave-web").value = "";
        ocultar("clave-web");
        msg("msg-entrar", "");
        await abrirApp();
      } else {
        msg("msg-entrar", j.error || ("Error " + r.status + " del T-Deck."), "mal");
      }
    } catch (e) {
      fallo(e, "msg-entrar");
    } finally {
      $("entrar").disabled = false;
    }
  }

  // Lo que se ve tras entrar (y nada de la bóveda antes).
  async function abrirApp() {
    $("v-entrar").hidden = true;
    $("v-app").hidden = false;
    $("sesion").hidden = false;
    try {
      var e = await api("GET", "/api/estado");
      maxArchivo = e.max_archivo || maxArchivo;
      maxCsv = e.max_csv || maxCsv;
      msg("msg", "Dentro. En el T-Deck: " + e.notas + " notas, " + e.claves + " contraseñas, " + e.archivos + " archivos y " + (e.grabaciones || 0) + " grabaciones.", "bien");
    } catch (x) { fallo(x); }
    pestana("p-notas");
  }

  // Se borra de la página todo lo de la bóveda.
  function vaciarTodo() {
    token = null;
    editando = null;
    sitios = [];
    grupo = -1;
    cuentas = { mias: 0, google: 0 };
    archivos = [];
    grabaciones = [];
    soltarAudio();
    ["lista-notas", "lista-claves", "lista-archivos", "lista-grabaciones", "resumen"].forEach(function (id) { $(id).replaceChildren(); });
    ["nota-t", "nota-x", "clave-w", "clave-u", "clave-p", "clave-n", "clave-o", "buscar", "clave-web"].forEach(function (id) { $(id).value = ""; });
    ocultar("clave-p");
    sugCerrar();
    ocultar("clave-web");
    $("subir").value = "";
    $("csv").value = "";
    $("dialogo").hidden = true;
  }
  function salirSinSesion(texto) {
    vaciarTodo();
    $("v-app").hidden = true;
    $("sesion").hidden = true;
    $("v-entrar").hidden = false;
    msg("msg-entrar", texto, "mal");
  }
  async function salir() {
    if (!(await sinCambiosPendientes())) return;
    try { await pedir("POST", "/api/salir", "{}"); } catch (e) { /* la sesión se cierra igual en esta página */ }
    vaciarTodo();
    $("v-app").hidden = true;
    $("sesion").hidden = true;
    $("v-entrar").hidden = false;
    msg("msg-entrar", "Has salido. Para volver a entrar, escribe la contraseña web (o escanea el código QR nuevo del T-Deck).", "bien");
  }

  // Reloj de la sesión.
  setInterval(function () {
    if (!token) return;
    var q = Math.max(0, caducaEn - Date.now());
    if (q === 0) {
      salirSinSesion("La sesión ha caducado (5 min sin usarla). Vuelve a entrar.");
      return;
    }
    var s = Math.ceil(q / 1000);
    $("caduca").textContent = "Sin usarla, se cierra en " + Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0");
  }, 1000);

  // Escribir cuenta como uso (para la sesión y para el bloqueo del T-Deck).
  function usando() {
    if (!token || Date.now() - ultimoAviso < 60000) return;
    ultimoAviso = Date.now();
    pedir("GET", "/api/estado").catch(function () {});
  }

  // --- Ver / ocultar contraseñas ---------------------------------------------------------------------------
  function ocultar(id) {
    $(id).type = "password";
    var b = document.querySelector('.ojo[data-campo="' + id + '"]');
    if (b) b.textContent = "Ver";
  }
  document.querySelectorAll(".ojo").forEach(function (b) {
    b.addEventListener("click", function () {
      var c = $(b.dataset.campo);
      var ver = c.type === "password";
      c.type = ver ? "text" : "password";
      b.textContent = ver ? "Ocultar" : "Ver";
    });
  });

  // --- «¿Guardar o descartar cambios?» -----------------------------------------------------------------------
  function preguntar(texto, b1, b2, b3) {
    return new Promise(function (listo) {
      $("dialogo-txt").textContent = texto;
      var botones = [b1, b2, b3];
      [1, 2, 3].forEach(function (i) {
        var b = $("dialogo-" + i);
        b.hidden = !botones[i - 1];
        b.textContent = botones[i - 1] || "";
        b.onclick = function () { $("dialogo").hidden = true; listo(i); };
      });
      $("dialogo").hidden = false;
      $("dialogo-1").focus();
    });
  }
  function hayCambios() {
    if (!editando) return false;
    return JSON.stringify(valores(editando.tipo)) !== editando.original;
  }
  function valores(tipo) {
    if (tipo === "nota") return [$("nota-t").value, $("nota-x").value, Number($("nota-c").value)];
    return [$("clave-w").value, $("clave-u").value, $("clave-p").value, $("clave-n").value, $("clave-o").value];
  }
  // true = se puede salir del editor (guardado, descartado o sin cambios).
  async function sinCambiosPendientes() {
    if (!hayCambios()) return true;
    var r = await preguntar("Hay cambios sin guardar. ¿Guardar o descartar los cambios?", "Guardar", "Descartar", "Seguir editando");
    if (r === 1) return editando.tipo === "nota" ? guardarNota(false) : guardarClave(false);
    return r === 2;
  }
  window.addEventListener("beforeunload", function (e) {
    if (hayCambios()) { e.preventDefault(); e.returnValue = ""; }
  });

  // --- Pestañas ---------------------------------------------------------------------------------------------
  function verPanel(id) {
    document.querySelectorAll(".panel").forEach(function (p) { p.hidden = p.id !== id; });
  }
  async function pestana(id) {
    if (!(await sinCambiosPendientes())) return;
    cerrarEditor();
    document.querySelectorAll("#pestanas button").forEach(function (b) {
      b.classList.toggle("activa", b.dataset.panel === id);
    });
    soltarAudio();
    verPanel(id);
    if (id === "p-notas") cargarNotas();
    else if (id === "p-claves") cargarClaves();
    else if (id === "p-archivos") cargarArchivos();
    else if (id === "p-grabaciones") cargarGrabaciones();
  }
  document.querySelectorAll("#pestanas button").forEach(function (b) {
    b.addEventListener("click", function () { msg("msg", ""); pestana(b.dataset.panel); });
  });
  function cerrarEditor() {
    editando = null;
    ["nota-t", "nota-x", "clave-w", "clave-u", "clave-p", "clave-n", "clave-o"].forEach(function (id) { $(id).value = ""; });
    ocultar("clave-p");
    sugCerrar();   // (lo sugerido, fuera de la página)
  }

  // --- Notas ------------------------------------------------------------------------------------------------
  async function cargarNotas() {
    var ul = $("lista-notas");
    try {
      var j = await api("GET", "/api/notas");
      ul.replaceChildren();
      if (!j.notas.length) ul.append(el("li", "vacia", "No hay notas."));
      j.notas.forEach(function (n) {
        var b = el("button", "fila");
        b.type = "button";
        b.append(el("span", "punto c" + (n.c || 0)), el("span", null, n.t));
        b.addEventListener("click", function () { abrirNota(n.id); });
        var li = el("li");
        li.append(b);
        ul.append(li);
      });
    } catch (e) { fallo(e); }
  }
  async function abrirNota(id) {
    var n = { id: 0, t: "", x: "", c: 0 };
    try {
      if (id) n = await api("GET", "/api/nota?id=" + id);
    } catch (e) { fallo(e); return; }
    $("nota-t").value = n.t || "";
    $("nota-x").value = n.x || "";
    $("nota-c").value = String(n.c || 0);
    $("nota-borrar").hidden = !id;
    editando = { tipo: "nota", id: id || 0, original: "" };
    editando.original = JSON.stringify(valores("nota"));
    msg("msg", id ? "" : "Nota nueva.");
    verPanel("p-nota");
    $(id ? "nota-x" : "nota-t").focus();
  }
  async function guardarNota(volver) {
    if (!editando || editando.tipo !== "nota") return false;
    var v = valores("nota");
    try {
      var j = await api("POST", "/api/nota", { id: editando.id, t: v[0], x: v[1], c: v[2] });
      editando.id = j.id || editando.id;
      editando.original = JSON.stringify(v);
      msg("msg", "Nota guardada (cifrada en el T-Deck).", "bien");
      if (volver !== false) { cerrarEditor(); verPanel("p-notas"); cargarNotas(); }
      return true;
    } catch (e) { fallo(e); return false; }
  }
  $("nota-nueva").addEventListener("click", function () { abrirNota(0); });
  $("nota-guardar").addEventListener("click", function () { guardarNota(true); });
  $("nota-volver").addEventListener("click", async function () {
    if (!(await sinCambiosPendientes())) return;
    cerrarEditor();
    verPanel("p-notas");
    cargarNotas();
  });
  $("nota-borrar").addEventListener("click", async function () {
    if (!editando || !editando.id) return;
    if ((await preguntar("¿Borrar esta nota? No se puede deshacer.", "Borrar", "Cancelar")) !== 1) return;
    try {
      await api("POST", "/api/nota/borrar", { id: editando.id });
      msg("msg", "Nota borrada.", "bien");
      cerrarEditor();
      verPanel("p-notas");
      cargarNotas();
    } catch (e) { fallo(e); }
  });

  // --- Contraseñas ------------------------------------------------------------------------------------------
  function plegar(s) {
    return String(s || "").normalize("NFD").replace(/[̀-ͯ]/g, "").toLowerCase();
  }
  async function cargarClaves() {
    try {
      var j = await api("GET", "/api/claves");
      sitios = j.sitios || [];
      cuentas = { mias: j.mias || 0, google: j.google || 0 };
      if (grupo < 0) grupo = (!cuentas.mias && cuentas.google) ? 1 : 0;   // al entrar: el que tenga algo
      pintarClaves();
    } catch (e) { fallo(e); }
  }
  // Dos grupos: «Mías» y «Google (CSV)». Cada uno con su lista.
  function pintarGrupos() {
    $("grupo-mias").textContent = "Mías (" + cuentas.mias + ")";
    $("grupo-google").textContent = "Google · CSV (" + cuentas.google + ")";
    $("grupo-mias").classList.toggle("activa", grupo !== 1);
    $("grupo-google").classList.toggle("activa", grupo === 1);
  }
  ["grupo-mias", "grupo-google"].forEach(function (id, g) {
    $(id).addEventListener("click", function () { grupo = g; pintarClaves(); });
  });
  function pintarClaves() {
    var ul = $("lista-claves");
    ul.replaceChildren();
    pintarGrupos();
    var q = plegar($("buscar").value.trim());
    var hay = 0;
    sitios.forEach(function (s) {
      if ((s.g || 0) !== (grupo === 1 ? 1 : 0)) return;
      var entradas = s.e.filter(function (x) {
        return !q || [s.n, s.s, x.u, x.w, x.n].some(function (c) { return plegar(c).indexOf(q) >= 0; });
      });
      if (!entradas.length) return;
      ul.append(el("li", "sitio", s.n));
      entradas.forEach(function (x) {
        var b = el("button", "fila");
        b.type = "button";
        b.append(el("span", null, x.u || "(sin usuario)"));
        if (x.n && x.n !== s.n) b.append(el("span", "peq", x.n));
        b.addEventListener("click", function () { abrirClave(x.id); });
        var li = el("li");
        li.append(b);
        ul.append(li);
        hay++;
      });
    });
    if (!hay) ul.append(el("li", "vacia", q ? "Nada coincide." : grupo === 1 ?
      "No hay contraseñas del CSV de Google. Puedes importarlo en la pestaña «Importar»." :
      "No hay contraseñas tuyas. Pulsa «+ Nueva contraseña»."));
  }
  $("buscar").addEventListener("input", pintarClaves);
  async function abrirClave(id) {
    var c = { id: 0, w: "", n: "", u: "", p: "", o: "" };
    try {
      if (id) c = await api("GET", "/api/clave?id=" + id);
    } catch (e) { fallo(e); return; }
    $("clave-w").value = c.w || "";
    $("clave-u").value = c.u || "";
    $("clave-p").value = c.p || "";
    $("clave-n").value = c.n || "";
    $("clave-o").value = c.o || "";
    ocultar("clave-p");
    sugCerrar();
    $("clave-borrar").hidden = !id;
    $("clave-grupo").hidden = $("clave-mias").hidden = !(id && c.g === 1);
    editando = { tipo: "clave", id: id || 0, original: "" };
    editando.original = JSON.stringify(valores("clave"));
    msg("msg", id ? "" : "Contraseña nueva.");
    verPanel("p-clave");
    $(id ? "clave-u" : "clave-w").focus();
  }
  // 'mias': «Pasar a Mis contraseñas» (se guarda y cambia de grupo). Las nuevas siempre son «Mías».
  async function guardarClave(volver, mias) {
    if (!editando || editando.tipo !== "clave") return false;
    var v = valores("clave");
    try {
      var nueva = !editando.id;
      var j = await api("POST", "/api/clave", { id: editando.id, w: v[0], u: v[1], p: v[2], n: v[3], o: v[4], mias: !!mias });
      editando.id = j.id || editando.id;
      editando.original = JSON.stringify(v);
      if (nueva || mias) grupo = 0;   // para verla en su lista
      msg("msg", mias ? "Pasada a «Mis contraseñas» (cifrada en el T-Deck)." : "Contraseña guardada (cifrada en el T-Deck).", "bien");
      if (volver !== false) { cerrarEditor(); verPanel("p-claves"); cargarClaves(); }
      return true;
    } catch (e) { fallo(e); return false; }
  }
  // --- «Sugerir contraseña»: la crea el T-Deck ----------------------------------
  function sugLeer() {
    var s = document.querySelector('input[name="sug-s"]:checked');
    var j = 0;
    [1, 2, 4].forEach(function (b) { if ($("sug-j" + b).checked) j |= b; });
    return { l: Number($("sug-l").value), j: j, s: s ? Number(s.value) : 2, m: $("sug-m").value, sp: $("sug-sp").checked ? 1 : 0 };
  }
  function sugPintar(o) {
    $("sug-l").value = o.l;
    $("sug-l-n").textContent = o.l;
    [1, 2, 4].forEach(function (b) { $("sug-j" + b).checked = !!(o.j & b); });
    document.querySelectorAll('input[name="sug-s"]').forEach(function (r) { r.checked = Number(r.value) === o.s; });
    $("sug-m").value = o.m || "";
    $("sug-m").hidden = o.s !== 3;
    $("sug-sp").checked = !!o.sp;
  }
  async function sugGenerar() {
    try {
      var r = await api("POST", "/api/generar", sugLeer());
      $("sug-p").value = r.p || "";
      sugPintar(r);   // (lo que vale de verdad: p. ej. «Los míos» solo con signos)
      msg("sug-info", "Unos " + r.bits + " bits de azar: " + r.fuerza + ".", "bien");
    } catch (e) {
      $("sug-p").value = "";
      fallo(e, "sug-info");
    }
  }
  async function sugAbrir() {
    try {
      var o = await api("GET", "/api/generador");
      $("sug-todos").textContent = String(o.todos || "").split("").join(" ");
      $("sug-l").min = o.min;
      $("sug-l").max = o.max;
      sugPintar(o);
    } catch (e) { fallo(e); return; }
    $("sugerir").hidden = false;
    $("clave-sugerir").hidden = true;
    ocultar("sug-p");
    await sugGenerar();
    $("sug-usar").focus();
  }
  function sugCerrar() {
    $("sugerir").hidden = true;
    $("clave-sugerir").hidden = false;
    $("sug-p").value = "";
    ocultar("sug-p");
    msg("sug-info", "");
  }
  $("clave-sugerir").addEventListener("click", sugAbrir);
  $("sug-otra").addEventListener("click", sugGenerar);
  $("sug-cerrar").addEventListener("click", sugCerrar);
  $("sug-usar").addEventListener("click", function () {
    if (!$("sug-p").value) return;
    $("clave-p").value = $("sug-p").value;
    sugCerrar();
    msg("msg", "Contraseña puesta: pulsa «Guardar» para guardarla.", "bien");
    $("clave-p").focus();
  });
  $("sug-l").addEventListener("input", function () { $("sug-l-n").textContent = $("sug-l").value; });
  ["sug-l", "sug-sp", "sug-m"].forEach(function (id) { $(id).addEventListener("change", sugGenerar); });
  [1, 2, 4].forEach(function (b) {
    $("sug-j" + b).addEventListener("change", function () {
      if (!sugLeer().j) { $("sug-j" + b).checked = true; return; }   // al menos letras o números
      sugGenerar();
    });
  });
  document.querySelectorAll('input[name="sug-s"]').forEach(function (r) {
    r.addEventListener("change", function () {
      $("sug-m").hidden = r.value !== "3";
      if (r.value === "3" && !$("sug-m").value) {
        $("sug-p").value = "";
        msg("sug-info", "Escribe en «Los míos» los símbolos que quieres (p. ej. -_.!).", "mal");
        $("sug-m").focus();
        return;
      }
      sugGenerar();
    });
  });
  $("sug-m").addEventListener("keydown", function (e) { if (e.key === "Enter") { e.preventDefault(); sugGenerar(); } });

  $("clave-nueva").addEventListener("click", function () { abrirClave(0); });
  $("clave-guardar").addEventListener("click", function () { guardarClave(true); });
  $("clave-mias").addEventListener("click", function () { guardarClave(true, true); });
  $("clave-volver").addEventListener("click", async function () {
    if (!(await sinCambiosPendientes())) return;
    cerrarEditor();
    verPanel("p-claves");
    cargarClaves();
  });
  $("clave-borrar").addEventListener("click", async function () {
    if (!editando || !editando.id) return;
    if ((await preguntar("¿Borrar esta contraseña? No se puede deshacer.", "Borrar", "Cancelar")) !== 1) return;
    try {
      await api("POST", "/api/clave/borrar", { id: editando.id });
      msg("msg", "Contraseña borrada.", "bien");
      cerrarEditor();
      verPanel("p-claves");
      cargarClaves();
    } catch (e) { fallo(e); }
  });
  ["nota-t", "nota-x", "clave-w", "clave-u", "clave-p", "clave-n", "clave-o"].forEach(function (id) {
    $(id).addEventListener("input", usando);
  });

  // --- Archivos de texto -------------------------------------------------------------------------------------
  function tam(n) { return n < 1024 ? n + " B" : (n / 1024).toFixed(1).replace(".", ",") + " KB"; }
  function fecha(m) {
    if (!m) return "";
    var d = new Date(m * 1000);
    return d.toLocaleDateString("es-ES") + " " + d.toLocaleTimeString("es-ES", { hour: "2-digit", minute: "2-digit" });
  }
  async function cargarArchivos() {
    var ul = $("lista-archivos");
    try {
      var j = await api("GET", "/api/archivos");
      archivos = j.archivos || [];
      ul.replaceChildren();
      if (!archivos.length) ul.append(el("li", "vacia", "No hay archivos."));
      archivos.forEach(function (a) {
        var li = el("li", "archivo");
        var bajar = el("button", null, "Bajar");
        bajar.type = "button";
        bajar.addEventListener("click", function () { bajarArchivo(a); });
        var borrar = el("button", "peligro", "Borrar");
        borrar.type = "button";
        borrar.addEventListener("click", function () { borrarArchivo(a); });
        li.append(el("span", "nombre", a.n), el("span", "peq", tam(a.t) + (a.m ? " · " + fecha(a.m) : "")), bajar, borrar);
        ul.append(li);
      });
    } catch (e) { fallo(e); }
  }
  async function bajarArchivo(a) {
    try {
      var r = await pedir("GET", "/api/archivo?id=" + a.id);
      if (!r.ok) { var j = await leer(r); throw new Error(j.error || ("Error " + r.status)); }
      var blob = await r.blob();
      var url = URL.createObjectURL(blob);
      var enlace = el("a");
      enlace.href = url;
      enlace.download = a.n;
      document.body.append(enlace);
      enlace.click();
      enlace.remove();
      setTimeout(function () { URL.revokeObjectURL(url); }, 10000);
      msg("msg", "«" + a.n + "» descargado (en el móvil ya no va cifrado).", "bien");
    } catch (e) { fallo(e); }
  }
  async function borrarArchivo(a) {
    if ((await preguntar("¿Borrar «" + a.n + "» del T-Deck? No se puede deshacer.", "Borrar", "Cancelar")) !== 1) return;
    try {
      await api("POST", "/api/archivo/borrar", { id: a.id });
      msg("msg", "Archivo borrado.", "bien");
      cargarArchivos();
    } catch (e) { fallo(e); }
  }
  // --- Grabaciones (la Grabadora del T-Deck) ------------------------------------------------------------------
  function duracion(ms) {
    var s = Math.floor((ms || 0) / 1000);
    return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0");
  }
  function soltarAudio() {
    var a = $("reproductor");
    a.pause();
    a.removeAttribute("src");
    a.load();
    a.hidden = true;
    if (audioUrl) { URL.revokeObjectURL(audioUrl); audioUrl = null; }
  }
  async function cargarGrabaciones() {
    var ul = $("lista-grabaciones");
    try {
      var j = await api("GET", "/api/grabaciones");
      grabaciones = j.grabaciones || [];
      ul.replaceChildren();
      if (!grabaciones.length) ul.append(el("li", "vacia", "No hay grabaciones."));
      grabaciones.forEach(function (g) {
        var li = el("li", "archivo");
        var oir = el("button", null, "Escuchar");
        oir.type = "button";
        oir.addEventListener("click", function () { escucharGrabacion(g); });
        var bajar = el("button", null, "Bajar .wav");
        bajar.type = "button";
        bajar.addEventListener("click", function () { bajarGrabacion(g); });
        li.append(el("span", "nombre", g.n),
          el("span", "peq", duracion(g.ms) + (g.m ? " · " + fecha(g.m) : "") + (g.r ? " · recuperada tras un corte" : "")),
          oir, bajar);
        ul.append(li);
      });
    } catch (e) { fallo(e); }
  }
  // El .wav entero (cabecera de 44 bytes + el audio). Si el T-Deck corta a mitad (un trozo que no descifra o la
  // conexión que se cae), llega más corto: no se da por bueno.
  async function wavGrabacion(g) {
    msg("msg", "Descifrando «" + g.n + "» en el T-Deck…");
    var r = await pedir("GET", "/api/grabacion?id=" + g.id);
    if (!r.ok) { var j = await leer(r); throw new Error(j.error || ("Error " + r.status + " del T-Deck.")); }
    var blob = await r.blob();
    if (blob.size !== g.b + 44) throw new Error("La grabación ha llegado incompleta. Vuelve a intentarlo.");
    return blob;
  }
  async function escucharGrabacion(g) {
    try {
      var blob = await wavGrabacion(g);
      soltarAudio();
      audioUrl = URL.createObjectURL(new Blob([blob], { type: "audio/wav" }));
      var a = $("reproductor");
      a.src = audioUrl;
      a.hidden = false;
      a.play().catch(function () { /* el navegador puede pedir pulsar el botón de play */ });
      msg("msg", "«" + g.n + "» (" + duracion(g.ms) + ")", "bien");
    } catch (e) { fallo(e); }
  }
  async function bajarGrabacion(g) {
    try {
      var blob = await wavGrabacion(g);
      var url = URL.createObjectURL(blob);
      var enlace = el("a");
      enlace.href = url;
      enlace.download = g.n.replace(/[\\/:*?"<>|]/g, "_") + ".wav";
      document.body.append(enlace);
      enlace.click();
      enlace.remove();
      setTimeout(function () { URL.revokeObjectURL(url); }, 10000);
      msg("msg", "«" + g.n + "» descargada como .wav (en el móvil ya no va cifrada).", "bien");
    } catch (e) { fallo(e); }
  }

  $("subir").addEventListener("change", async function () {
    var f = this.files && this.files[0];
    this.value = "";
    if (!f) return;
    if (!/\.(txt|md|csv)$/i.test(f.name)) { msg("msg", "Solo se pueden subir archivos de texto: .txt, .md o .csv.", "mal"); return; }
    if (f.size > maxArchivo) { msg("msg", "«" + f.name + "» pasa de 64 KB.", "mal"); return; }
    msg("msg", "Subiendo «" + f.name + "»…");
    try {
      // Cuerpo: el nombre, un salto de línea y el contenido.
      var r = await pedir("POST", "/api/archivo", new Blob([f.name + "\n", f]), "application/octet-stream");
      var j = await leer(r);
      if (!r.ok) throw new Error(j.error || ("Error " + r.status));
      msg("msg", "«" + f.name + "» guardado cifrado en el T-Deck.", "bien");
      cargarArchivos();
    } catch (e) { fallo(e); }
  });

  // --- Importar el CSV de Google -----------------------------------------------------------------------------
  $("csv").addEventListener("change", async function () {
    var f = this.files && this.files[0];
    this.value = "";
    var res = $("resumen");
    res.replaceChildren();
    if (!f) return;
    if (f.size > maxCsv) { msg("msg", "El archivo pasa de 512 KB.", "mal"); return; }
    msg("msg", "Importando «" + f.name + "»…");
    try {
      var r = await pedir("POST", "/api/csv", f, "text/csv");
      var j = await leer(r);
      if (!r.ok) throw new Error(j.error || ("Error " + r.status));
      msg("msg", j.nuevas ? "Importadas " + j.nuevas + " contraseñas nuevas (cifradas en el T-Deck)." : "No había ninguna contraseña nueva.", "bien");
      var ul = el("ul");
      [["Filas leídas", j.filas], ["Nuevas (añadidas)", j.nuevas], ["Ya estaban, iguales", j.repetidas],
       ["Ya estaban con OTRA contraseña (no se han tocado: revísalas)", j.distintas],
       ["Vacías (sin web, o sin usuario ni contraseña)", j.vacias], ["Demasiado largas (no se han añadido)", j.largas],
       ["No caben (bóveda llena)", j.sin_sitio]].forEach(function (x) {
        if (x[1]) ul.append(el("li", null, x[0] + ": " + x[1]));
      });
      res.append(ul);
      if (j.avisos && j.avisos.length) {
        res.append(el("p", null, "Para revisar a mano:"));
        var ua = el("ul");
        j.avisos.forEach(function (a) {
          ua.append(el("li", null, a.w + " · " + (a.u || "(sin usuario)") + (a.larga ? " — demasiado larga" : " — otra contraseña")));
        });
        res.append(ua);
      }
    } catch (e) { fallo(e); }
  });

  // --- Arranque ---------------------------------------------------------------------------------------------
  $("entrar").addEventListener("click", function () {
    var c = $("clave-web").value;
    if (!c.trim()) { msg("msg-entrar", "Escribe la contraseña web del T-Deck.", "mal"); return; }
    entrar({ clave: c });
  });
  $("clave-web").addEventListener("keydown", function (e) { if (e.key === "Enter") $("entrar").click(); });
  $("salir").addEventListener("click", salir);
  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape" && !$("dialogo").hidden) $("dialogo-3").hidden ? $("dialogo-2").click() : $("dialogo-3").click();
  });

  // QR de un solo uso: https://192.168.4.1/#t=<código>. Se quita enseguida de la barra de direcciones.
  var m = /^#t=([a-z2-7]{26})$/.exec(location.hash || "");
  if (location.hash) history.replaceState(null, "", location.pathname);
  if (m) entrar({ qr: m[1] });
})();
