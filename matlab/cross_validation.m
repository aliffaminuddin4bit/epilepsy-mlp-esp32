% cross_validation.m
% Held-out accuracy of the 8-25-5 MLP design, using base MATLAB only
% (no Deep Learning Toolbox needed).
%
% Why: the deployed network's 80.80% is measured on all 500 samples, and
% about 70% of them were used for training. The original train/test split
% cannot be recovered without the toolbox, so this script estimates how
% the same design performs on EEG samples it has never seen.
%
% Method: stratified 5-fold cross-validation, repeated 10 times (50 runs).
%   In each run 4 folds (400 samples) are used for training and 1 fold
%   (100 samples) is held out for testing. Inside the 400, 15% is kept
%   for early stopping, like patternnet's validation set.
%   Network: 8 inputs -> 25 tanh -> 5 softmax, cross-entropy loss,
%   resilient backpropagation (trainrp defaults: delta0 0.07, x1.2 / x0.5,
%   deltamax 50, max_fail 6, 1000 epochs). Inputs scaled to [-1, 1] with
%   min-max values from the training part only.
%
% Inputs : dashboard_data.csv (Input_x1..x8), target.csv (5 x 500 one-hot)
% Outputs: Results/CrossValidation_Runs.csv, Results/CrossValidation_Summary.txt

clc; clear;
D = readtable('dashboard_data.csv');
X = [D.Input_x1 D.Input_x2 D.Input_x3 D.Input_x4 D.Input_x5 D.Input_x6 D.Input_x7 D.Input_x8]';
T = readmatrix('target.csv');
[~, y] = max(T, [], 1);
N = size(X, 2); K = 5; R = 10; C = 5;

rng(2026, 'twister');
runs = [];
cmAll = zeros(C);
for r = 1:R
    fold = zeros(1, N);
    for c = 1:C                      % stratified: 20 of each class per fold
        idx = find(y == c);
        idx = idx(randperm(numel(idx)));
        fold(idx) = mod(0:numel(idx)-1, K) + 1;
    end
    for k = 1:K
        te = find(fold == k);
        tr = find(fold ~= k);
        tr = tr(randperm(numel(tr)));
        nv = round(0.15 * numel(tr));
        va = tr(1:nv); tr = tr(nv+1:end);

        lo = min(X(:, [tr va]), [], 2); hi = max(X(:, [tr va]), [], 2);
        sc = @(A) 2 * (A - lo) ./ (hi - lo) - 1;
        net = trainRp(sc(X(:, tr)), T(:, tr), sc(X(:, va)), T(:, va));

        pTe = fwd(net, sc(X(:, te))); [~, yhTe] = max(pTe, [], 1);
        pTr = fwd(net, sc(X(:, tr))); [~, yhTr] = max(pTr, [], 1);
        accTe = mean(yhTe == y(te)); accTr = mean(yhTr == y(tr));
        g = y(te) == 5; p = yhTe == 5;
        sens = sum(g & p) / sum(g); spec = sum(~g & ~p) / sum(~g);
        for i = 1:numel(te), cmAll(y(te(i)), yhTe(i)) = cmAll(y(te(i)), yhTe(i)) + 1; end
        runs = [runs; r k accTr accTe sens spec]; %#ok<AGROW>
    end
    fprintf('Repeat %2d: mean held-out accuracy %.2f%%\n', r, 100 * mean(runs(runs(:,1) == r, 4)));
end

if ~exist('Results', 'dir'), mkdir('Results'); end
writetable(array2table(runs, 'VariableNames', {'Repeat','Fold','TrainAcc','TestAcc','SeizureSens','SeizureSpec'}), ...
    'Results/CrossValidation_Runs.csv');

m = mean(runs); s = std(runs);
recall = diag(cmAll)' ./ sum(cmAll, 2)';
fid = fopen('Results/CrossValidation_Summary.txt', 'w');
out = {sprintf('5-fold cross-validation x %d repeats (%d runs), 8-25-5 MLP, base MATLAB', R, size(runs, 1)), ...
       sprintf('Training accuracy : %.2f%% +/- %.2f', 100 * m(3), 100 * s(3)), ...
       sprintf('Held-out accuracy : %.2f%% +/- %.2f', 100 * m(4), 100 * s(4)), ...
       sprintf('Seizure (Z5) sens : %.2f%% +/- %.2f', 100 * m(5), 100 * s(5)), ...
       sprintf('Seizure (Z5) spec : %.2f%% +/- %.2f', 100 * m(6), 100 * s(6)), ...
       sprintf('Held-out recall Z1..Z5: %s', sprintf('%.1f%% ', 100 * recall)), ...
       'Pooled held-out confusion matrix (rows = truth Z1..Z5, cols = prediction):'};
for i = 1:numel(out), fprintf('%s\n', out{i}); fprintf(fid, '%s\n', out{i}); end
for i = 1:C, fprintf('%s\n', mat2str(cmAll(i, :))); fprintf(fid, '%s\n', mat2str(cmAll(i, :))); end
fclose(fid);

% ---------------------------------------------------------------------
function P = fwd(net, A)
    H = tanh(net.W1 * A + net.b1);
    Z = net.W2 * H + net.b2;
    Z = Z - max(Z, [], 1);
    E = exp(Z); P = E ./ sum(E, 1);
end

function L = xent(net, A, Tt)
    P = fwd(net, A);
    L = -sum(Tt .* log(max(P, 1e-12)), 'all') / size(A, 2);
end

function best = trainRp(Xt, Tt, Xv, Tv)
    nI = size(Xt, 1); nH = 25; nO = size(Tt, 1); n = size(Xt, 2);
    beta = 0.7 * nH ^ (1 / nI);                % Nguyen-Widrow style init
    W1 = rand(nH, nI) * 2 - 1; W1 = beta * W1 ./ vecnorm(W1, 2, 2);
    net.W1 = W1; net.b1 = beta * (rand(nH, 1) * 2 - 1);
    net.W2 = (rand(nO, nH) * 2 - 1) * 0.5; net.b2 = (rand(nO, 1) * 2 - 1) * 0.5;
    f = {'W1', 'b1', 'W2', 'b2'};
    for i = 1:4, dl.(f{i}) = 0.07 * ones(size(net.(f{i}))); gp.(f{i}) = zeros(size(net.(f{i}))); end
    best = net; bestV = xent(net, Xv, Tv); fails = 0;
    for ep = 1:1000
        H = tanh(net.W1 * Xt + net.b1);
        Z = net.W2 * H + net.b2; Z = Z - max(Z, [], 1);
        E = exp(Z); P = E ./ sum(E, 1);
        dZ = (P - Tt) / n;
        g.W2 = dZ * H'; g.b2 = sum(dZ, 2);
        dH = (net.W2' * dZ) .* (1 - H .^ 2);
        g.W1 = dH * Xt'; g.b1 = sum(dH, 2);
        for i = 1:4
            k = f{i}; s = g.(k) .* gp.(k);
            dl.(k)(s > 0) = min(dl.(k)(s > 0) * 1.2, 50);
            dl.(k)(s < 0) = dl.(k)(s < 0) * 0.5;
            g.(k)(s < 0) = 0;
            net.(k) = net.(k) - sign(g.(k)) .* dl.(k);
            gp.(k) = g.(k);
        end
        v = xent(net, Xv, Tv);
        if v < bestV, bestV = v; best = net; fails = 0; else, fails = fails + 1; end
        if fails >= 6, break; end
    end
end
