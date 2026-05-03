// AgriMind main.js — shared utilities
// Mark active nav link based on current path
document.addEventListener('DOMContentLoaded', () => {
  // Highlight active nav link
  const path = window.location.pathname;
  document.querySelectorAll('.nav-link').forEach(link => {
    if (link.getAttribute('href') === path) {
      link.classList.add('active');
    }
  });
});
